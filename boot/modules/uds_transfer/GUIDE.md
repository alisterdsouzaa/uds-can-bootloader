# Module Guide: `uds_transfer` (UDS Flash Download `0x34`/`0x36`/`0x37`)

## 1. Purpose & Responsibilities
Manages the complete firmware download lifecycle using **only `lbt` and `os_storage_*`** — meaning the exact same download state machine flashes STM32F446RE (4-byte writes, non-uniform sectors), TI MSPM0 (8-byte ECC writes, 1 KB pages), and PC `host_sim`!

## 2. Standard Automotive Flashing Sequence
```text
1. 0x10 03             -> Extended Diagnostic Session
2. 0x27 01 / 0x27 02   -> Unlock Extended Security
3. 0x31 01 02 03       -> Check Programming Preconditions
4. 0x10 02             -> Programming Session
5. 0x27 11 / 0x27 12   -> Unlock Programming Security
6. 0x2E F1 5A <fp>     -> Write Tester Fingerprint to NVM
7. 0x31 01 FF 00 <a,s> -> Erase Application Flash (send NRC 0x78 first!)
8. 0x34 00 44 <a,s>    -> RequestDownload -> ECU replies maxNumberOfBlockLength
9. 0x36 <bsc> <data>   -> TransferData loop (bsc = 1, 2, ..., 255, 0, 1, ...)
10. 0x37               -> RequestTransferExit
11. 0x31 01 02 02 <...>-> Check Memory CRC-32
12. 0x31 01 FF 01      -> Check Programming Dependencies (Header + CRC + Vector Table)
13. 0x11 01            -> Hard Reset -> Bootloader boots the newly flashed App!
```

## 3. Step-by-Step Implementation Checklist
1. **Step 1 (`uds_transfer_erase_memory`):** Validate `[address, size)` with `lbt`, convert `offset = address - info.base_addr`, call `os_storage_erase(OS_SD_FLASH_APP, offset, size)`.
2. **Step 2 (`uds_transfer_request_download`):** Validate inactive transfer, `data_fmt == 0x00`, `addr_len_fmt == 0x44`, LBT containment, and `address` alignment against `info.write_align_bytes`. Set `expected_bsc = 1U`.
3. **Step 3 (`uds_transfer_data`):** Check active (`0x24`), length (`0x13`), `bsc == expected_bsc` (`0x73`), remaining capacity (`0x71`). Program aligned chunks via `os_storage_write()` buffering any unaligned remainder in `align_buf`. Increment `expected_bsc` with 8-bit wrap (`0xFF -> 0x00`).
4. **Step 4 (`uds_transfer_exit`):** Verify `bytes_written == total_size`, pad any remaining bytes in `align_buf` with `0xFF` and flush, clear `active`.
5. **Step 5 (`uds_transfer_check_memory`):** Compute streaming CRC-32 in 256-byte chunks via `os_storage_read(OS_SD_FLASH_APP, ...)` and compare to `expected_crc32`.
6. **Step 6 (`uds_transfer_check_dependencies`):** Read `OS_SD_APP_HEADER`, validate via `img_header_validate_raw()`, verify streaming CRC-32 over `[0, image_len)`, and call `os_sys_validate_app_entry()`.

## 4. Common Pitfalls & Edge Cases
- **BSC Wrap-Around:** ISO 14229-1 starts `blockSequenceCounter` at `0x01`, increments to `0xFF`, and then wraps to **`0x00`** (NOT `0x01`!). A 448 KB image with 1024 B blocks takes ~448 blocks, so wrap-around WILL happen!
- **Write Alignment Across `0x36` Chunks:** If the tester sends a chunk whose size is not a multiple of `write_align_bytes` (e.g., 8 bytes on TI MSPM0 ECC Flash), carry the leftover bytes in `s_xfer.align_buf` and prepend them to the next `0x36` block (or pad with `0xFF` on `0x37`).
- **Send `NRC 0x78` Before Erase:** Erasing STM32F4's 128 KB sectors exceeds `P2 = 50 ms`; `uds_services.c` should call `uds_core_send_response_pending(0x31)` before calling `uds_transfer_erase_memory()`.

## 5. How to Test
```bash
mingw32-make BOARD=host_sim test
```
`tests/test_full_flash_flow.c` builds a synthetic signed app binary in memory, flashes it through `0x34`/`0x36`/`0x37` into `host_sim`'s virtual NOR Flash, and checks `0x31 01 02 02` + `0x31 01 FF 01`!
