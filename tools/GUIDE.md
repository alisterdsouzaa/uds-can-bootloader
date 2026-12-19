# Module Guide: `tools/` (Open-Source Post-Build & Flashing Tools)

## 1. Included Scripts
- **`img_sign.py` (Working!):** Pure Python stdlib post-build signer and verifier. Populates the 128-byte `img_header_t` (timestamp, version, magic, IEEE CRC-32 over image, IEEE CRC-32 over header) and writes both `_signed.bin` and `_signed.hex`.
  ```bash
  python tools/img_sign.py --self-test
  python tools/img_sign.py --verify build/stm32_f446re/app/app_signed.bin
  ```
- **`size_report.py` (Working!):** Prints Flash & RAM utilization bars automatically after every embedded link.
- **`check_isolation.py` (Working!):** Enforces that `boot/` and `shared/` contain zero MCU/vendor includes (`make check-isolation`).
- **`uds_flasher.py` (Skeleton for you to complete!):** Currently supports `--dry-run` offline verification and includes `demo_compute_key()`.

## 2. Implementing `uds_flasher.py` (Step-by-Step)
Install `pip install python-can can-isotp`, then follow `TODO(step 1)`..`TODO(step 6)` in `tools/uds_flasher.py`:
1. Create an ISO-TP stack with `txid=0x7E0`, `rxid=0x7E8`, 8-byte padding `0xAA`.
2. Write a helper `uds_request(payload)` that automatically keeps waiting when receiving `0x7F <SID> 0x78` (ResponsePending)!
3. Execute the full 13-step UDS download flow against **both** your STM32F446RE and your collaborator's TI board!
4. Print a transfer progress bar (`KB/s`, elapsed time) and confirm the new App's CAN heartbeat (`0x501`) starts after `0x11 01` HardReset.
