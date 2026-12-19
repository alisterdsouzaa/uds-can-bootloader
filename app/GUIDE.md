# Module Guide: `app/` (Minimal Plug-and-Play Demo Application)

## 1. Purpose
Shows the **exact 3 requirements** any application needs to plug into `open-uds-boot`:
1. **Link with `boards/<BOARD>/app.ld`** — places the vector table at `BOARD_APP_START_ADDR` and reserves the 128-byte `.app_header` (`NOLOAD`) slot at the end of the application partition.
2. **Sign post-build with `tools/img_sign.py`** — produces `app_signed.bin` / `app_signed.hex` with valid magic, timestamp, version, `image_crc32`, and `header_crc32`.
3. **Support Reprogramming Handover** — when receiving UDS `0x10 02` (Programming Session), send `0x7F 10 78`, write `HANDOVER_CMD_ENTER_PROG_SESSION` into `OS_SD_HANDOVER`, and call `os_sys_reset()`.

## 2. Why This Matters
Even if you later write a completely different application (say, FreeRTOS or CubeMX or TI DriverLib), you only need to keep those 3 rules — the bootloader in `boot/` never needs to change!

## 3. Experiment Ideas
- Build two versions of `app` with different versions:
  ```bash
  mingw32-make BOARD=stm32_f446re APP_VERSION=1.0.0.0.0 app
  mingw32-make BOARD=stm32_f446re APP_VERSION=2.1.0.0.0 app
  ```
- Flash v1.0, observe CAN heartbeat `0x501` reporting `AA 01 00 ...`, send `0x10 02`, flash v2.1 over CAN, reset, and watch `0x501` immediately report `AA 02 01 ...` and UDS `0x22 F1 89` report `2.1.0.0.0`!
