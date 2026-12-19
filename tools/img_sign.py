#!/usr/bin/env python3
"""
Post-build firmware image signer & verifier for open-uds-boot (pure Python stdlib).

Populates the 128-byte img_header_t at the end of a Flash partition:
  0x00..0x0F (16 B) : build_time[16]  ASCII "YYYYMMDDTHHMMSS\\0" (UTC)
  0x10..0x18 ( 9 B) : version         <HHHHB (major, minor, patch, variant, release_status)
  0x19..0x5F (71 B) : reserved        0xFF
  0x60..0x73 (20 B) : startup         <IIIII (magic, start_addr, image_len, image_crc32, header_crc32)
  0x74..0x7F (12 B) : pad             0xFF

CRC-32 algorithm: standard IEEE 802.3 (zlib.crc32 & 0xFFFFFFFF), identical to shared/src/crc32.c.
"""
from __future__ import annotations

import argparse
import datetime
import struct
import sys
import zlib
from pathlib import Path

IMG_HEADER_SIZE = 128
IMG_STARTUP_OFFSET = 0x60
IMG_STARTUP_CRC_LEN = 16
IMG_HEADER_MAGIC = 0xA5C3E10F
FILL_BYTE = 0xFF


def crc32_ieee(data: bytes) -> int:
    return zlib.crc32(data) & 0xFFFFFFFF


def parse_version(ver_str: str) -> tuple[int, int, int, int, int]:
    parts = [int(p) for p in ver_str.strip().split(".")]
    if len(parts) != 5:
        raise ValueError(f"Version must have 5 dot-separated integers (M.m.p.v.s), got: {ver_str!r}")
    major, minor, patch, variant, status = parts
    for name, val, limit in [
        ("major", major, 0xFFFF),
        ("minor", minor, 0xFFFF),
        ("patch", patch, 0xFFFF),
        ("variant", variant, 0xFFFF),
        ("release_status", status, 0xFF),
    ]:
        if not (0 <= val <= limit):
            raise ValueError(f"{name}={val} out of range 0..{limit}")
    return major, minor, patch, variant, status


def sign_binary(
    raw_bin: bytes,
    start_addr: int,
    partition_size: int,
    version: tuple[int, int, int, int, int],
    build_time: str | None = None,
) -> bytes:
    max_code_len = partition_size - IMG_HEADER_SIZE
    if len(raw_bin) > max_code_len:
        raise ValueError(
            f"Input binary ({len(raw_bin)} B) exceeds available partition code area ({max_code_len} B)"
        )
    if partition_size < IMG_HEADER_SIZE or (partition_size % 4) != 0:
        raise ValueError("partition_size must be >= 128 and 4-byte aligned")

    if build_time is None:
        build_time = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%S")
    time_bytes = build_time.encode("ascii")[:15].ljust(16, b"\x00")

    major, minor, patch, variant, status = version
    ver_bytes = struct.pack("<HHHHB", major, minor, patch, variant, status)
    reserved = bytes([FILL_BYTE]) * 71

    # Assemble everything before startup block (code + 0xFF padding + 96-byte header prefix)
    image_len = max_code_len + IMG_STARTUP_OFFSET
    padded_code = raw_bin + bytes([FILL_BYTE]) * (max_code_len - len(raw_bin))
    protected_region = padded_code + time_bytes + ver_bytes + reserved
    assert len(protected_region) == image_len

    image_crc = crc32_ieee(protected_region)
    startup_prefix = struct.pack("<IIII", IMG_HEADER_MAGIC, start_addr, image_len, image_crc)
    header_crc = crc32_ieee(startup_prefix)
    startup_block = startup_prefix + struct.pack("<I", header_crc)
    pad = bytes([FILL_BYTE]) * 12

    signed = protected_region + startup_block + pad
    assert len(signed) == partition_size
    return signed


def verify_signed_binary(signed_bin: bytes) -> dict[str, object]:
    if len(signed_bin) < IMG_HEADER_SIZE:
        raise ValueError(f"Binary too small ({len(signed_bin)} B)")

    hdr = signed_bin[-IMG_HEADER_SIZE:]
    build_time = hdr[0:16].split(b"\x00", 1)[0].decode("ascii", errors="replace")
    major, minor, patch, variant, status = struct.unpack("<HHHHB", hdr[0x10:0x19])
    magic, start_addr, image_len, image_crc, header_crc = struct.unpack("<IIIII", hdr[0x60:0x74])

    if magic != IMG_HEADER_MAGIC:
        raise ValueError(f"Invalid header magic: 0x{magic:08X} (expected 0x{IMG_HEADER_MAGIC:08X})")

    calc_hdr_crc = crc32_ieee(hdr[IMG_STARTUP_OFFSET : IMG_STARTUP_OFFSET + IMG_STARTUP_CRC_LEN])
    if calc_hdr_crc != header_crc:
        raise ValueError(f"Header CRC mismatch: calc=0x{calc_hdr_crc:08X}, stored=0x{header_crc:08X}")

    expected_img_len = len(signed_bin) - (IMG_HEADER_SIZE - IMG_STARTUP_OFFSET)
    if image_len != expected_img_len:
        raise ValueError(f"image_len mismatch: header={image_len}, expected={expected_img_len}")

    calc_img_crc = crc32_ieee(signed_bin[:image_len])
    if calc_img_crc != image_crc:
        raise ValueError(f"Image CRC mismatch: calc=0x{calc_img_crc:08X}, stored=0x{image_crc:08X}")

    return {
        "build_time": build_time,
        "version": f"{major}.{minor}.{patch}.{variant}.{status}",
        "start_addr": start_addr,
        "image_len": image_len,
        "image_crc32": image_crc,
        "header_crc32": header_crc,
    }


def write_intel_hex(data: bytes, base_addr: int, out_path: Path) -> None:
    """Write a binary image to standard 32-bit Extended Linear Address Intel HEX."""
    lines: list[str] = []
    cur_upper = -1
    chunk_size = 16

    for offset in range(0, len(data), chunk_size):
        addr = base_addr + offset
        upper = (addr >> 16) & 0xFFFF
        if upper != cur_upper:
            rec = struct.pack(">BBHBH", 2, 0, 0, 4, upper)
            csum = (-sum(rec)) & 0xFF
            lines.append(f":{rec.hex().upper()}{csum:02X}")
            cur_upper = upper

        chunk = data[offset : offset + chunk_size]
        # Skip pure 0xFF lines except the final 128-byte header slot so HEX files stay compact
        if offset < (len(data) - IMG_HEADER_SIZE) and all(b == 0xFF for b in chunk):
            continue

        low = addr & 0xFFFF
        rec = struct.pack(">BHB", len(chunk), low, 0) + chunk
        csum = (-sum(rec)) & 0xFF
        lines.append(f":{rec.hex().upper()}{csum:02X}")

    lines.append(":00000001FF")
    out_path.write_text("\n".join(lines) + "\n", encoding="ascii")


def run_self_test() -> int:
    dummy = bytes(range(256))
    signed = sign_binary(dummy, 0x08010000, 4096, (1, 2, 3, 4, 0), build_time="20261218T120000")
    info = verify_signed_binary(signed)
    assert info["build_time"] == "20261218T120000"
    assert info["version"] == "1.2.3.4.0"

    # Flip 1 bit in image and verify corruption is caught
    corrupted = bytearray(signed)
    corrupted[10] ^= 0x01
    try:
        verify_signed_binary(bytes(corrupted))
        raise AssertionError("Expected CRC failure on corrupted image")
    except ValueError as exc:
        assert "Image CRC mismatch" in str(exc)

    print(f"[img_sign] Self-test PASSED (version={info['version']}, img_crc=0x{info['image_crc32']:08X})")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Post-build image signer & verifier for open-uds-boot")
    ap.add_argument("--self-test", action="store_true", help="Run internal signer/verifier self-test")
    ap.add_argument("--verify", type=Path, help="Verify an existing signed .bin file")
    ap.add_argument("--input", type=Path, help="Unsigned input .bin file")
    ap.add_argument("--start-addr", type=lambda s: int(s, 0), help="Partition start address (e.g. 0x08010000)")
    ap.add_argument("--partition-size", type=lambda s: int(s, 0), help="Total partition size in bytes")
    ap.add_argument("--version", default="1.0.0.0.0", help="5-part version M.m.p.v.s")
    ap.add_argument("--build-time", default=None, help="Override UTC build time YYYYMMDDTHHMMSS")
    ap.add_argument("--out-bin", type=Path, help="Output signed .bin path")
    ap.add_argument("--out-hex", type=Path, help="Output signed .hex path")
    args = ap.parse_args()

    if args.self_test:
        return run_self_test()

    if args.verify is not None:
        info = verify_signed_binary(args.verify.read_bytes())
        print(
            f"[img_sign] VERIFIED {args.verify.name}: time={info['build_time']} "
            f"ver={info['version']} start=0x{info['start_addr']:08X} "
            f"len=0x{info['image_len']:X} crc=0x{info['image_crc32']:08X}"
        )
        return 0

    if not args.input or args.start_addr is None or args.partition_size is None or not args.out_bin:
        ap.error("Signing requires --input, --start-addr, --partition-size, and --out-bin")

    signed = sign_binary(
        raw_bin=args.input.read_bytes(),
        start_addr=args.start_addr,
        partition_size=args.partition_size,
        version=parse_version(args.version),
        build_time=args.build_time,
    )
    args.out_bin.parent.mkdir(parents=True, exist_ok=True)
    args.out_bin.write_bytes(signed)
    if args.out_hex is not None:
        write_intel_hex(signed, args.start_addr, args.out_hex)

    info = verify_signed_binary(signed)
    print(
        f"[img_sign] SIGNED {args.out_bin.name}: time={info['build_time']} "
        f"ver={info['version']} crc=0x{info['image_crc32']:08X}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
