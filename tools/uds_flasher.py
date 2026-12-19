#!/usr/bin/env python3
"""
PC UDS Flashing Client Skeleton for open-uds-boot.

Follow tools/GUIDE.md to wire up `python-can` + `can-isotp` (or your own ISO-TP client)
and flash `app_signed.bin` onto STM32F446RE or TI LaunchPad over CAN!
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

from img_sign import verify_signed_binary


def demo_compute_key(level: int, seed: bytes) -> bytes:
    """Matches uds_security_demo_compute_key() in boot/modules/uds_security/src/uds_security.c."""
    return bytes((((seed[i] ^ ((0xA5 + level) & 0xFF)) + (i * 7)) & 0xFF) for i in range(len(seed)))


def main() -> int:
    ap = argparse.ArgumentParser(description="UDS CAN Flasher for open-uds-boot")
    ap.add_argument("image", type=Path, help="Path to signed application binary (app_signed.bin)")
    ap.add_argument("--dry-run", action="store_true", help="Verify signed image offline without CAN")
    ap.add_argument("--interface", default="socketcan", help="python-can interface (socketcan, pcan, slcan, vector)")
    ap.add_argument("--channel", default="can0", help="CAN channel (e.g. can0, PCAN_USBBUS1, COM5)")
    ap.add_argument("--bitrate", type=int, default=500000, help="CAN bitrate (default: 500000)")
    args = ap.parse_args()

    raw = args.image.read_bytes()
    info = verify_signed_binary(raw)
    print(
        f"[uds_flasher] Verified image: version={info['version']} time={info['build_time']} "
        f"start=0x{info['start_addr']:08X} size={len(raw)} B crc=0x{info['image_crc32']:08X}"
    )

    if args.dry_run:
        print("[uds_flasher] --dry-run complete.")
        return 0

    # TODO(step 1): Open python-can Bus + ISO-TP transport (TX=0x7E0, RX=0x7E8).
    # TODO(step 2): Send 0x10 03 (Extended) -> 0x27 01/02 (Unlock L1 using demo_compute_key).
    # TODO(step 3): Send 0x31 01 02 03 (Check Preconditions) -> 0x10 02 (Programming) -> 0x27 11/12 (Unlock L11).
    # TODO(step 4): Send 0x2E F1 5A <16B fingerprint> -> 0x31 01 FF 00 <addr,size> (Erase, handle NRC 0x78!).
    # TODO(step 5): Send 0x34 00 44 <addr,size> -> loop 0x36 <bsc> <chunk> -> 0x37 (TransferExit).
    # TODO(step 6): Send 0x31 01 02 02 <addr,len,crc> (CheckMemory) -> 0x31 01 FF 01 (CheckDeps) -> 0x11 01 (HardReset).
    print("[uds_flasher] Live CAN flashing not implemented yet — follow tools/GUIDE.md!")
    return 1


if __name__ == "__main__":
    sys.exit(main())
