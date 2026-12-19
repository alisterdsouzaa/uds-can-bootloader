# Module Guide: `shared/`

## 1. Purpose & Responsibilities
`shared/` defines the **binary contracts** shared identically between:
- `boot/` (Bootloader)
- `app/` (Demo / Production Application)
- `tools/img_sign.py` (Post-build Python signer)
- `tests/` (PC host unit tests)

**Must NOT touch:** Any OS calls, CAN drivers, Flash drivers, or MCU headers. Pure C11 only.

## 2. Files Included (Already Implemented!)
- `include/platform_types.h` — `rc_t` status codes, `PACKED`, `UNUSED`, and endian-safe `be16/be32/le16/le32` helpers.
- `include/crc32.h` & `src/crc32.c` — Standard IEEE 802.3 CRC-32 (bitwise, zero lookup table to save Flash, streaming `init/update/final` for chunked Flash reads) + `crc16_ccitt()`.
- `include/img_header.h` — 128-byte packed `img_header_t` with `_Static_assert` checks, raw-byte decoder `img_header_decode()`, `img_header_validate_raw()`, and `img_version_to_uds_be()`.
- `include/handover.h` — 18-byte `handover_record_t` stored in no-init RAM across resets, sealed and verified with CRC-16.

## 3. Why Streaming CRC-32 & Raw-Byte Decoding Matter
1. **Streaming CRC-32:** You cannot fit a 448 KB application into a 256-byte stack buffer, and you must not dereference raw Flash addresses inside `boot/`. By calling `os_storage_read(OS_SD_FLASH_APP, chunk, offset, chunk_len)` in a loop and feeding each chunk into `crc32_update()`, the exact same validation code runs on STM32, TI, and `host_sim`.
2. **Explicit Endianness:** `img_header_decode()` reads Little-Endian fields explicitly byte-by-byte so even a Big-Endian TI Cortex-R MCU parses the exact same signed binary cleanly.

## 4. Optional Extensions You Can Try Later
- Replace the bitwise CRC-32 loop with a 256-entry table (or 16-entry nibble table) and benchmark speed vs Flash size!
- Add a SHA-256 / ECDSA signature field inside `reserved[71]` (or extend the header to 256 bytes) once basic UDS flashing works.

## 5. How to Test
```bash
mingw32-make BOARD=host_sim test
python tools/img_sign.py --self-test
```
`test_crc32` checks the classic IEEE vector `"123456789" -> 0xCBF43926` and streaming-vs-oneshot equivalence; `test_img_header` validates encoding, magic rejection, and single-bit corruption detection.
