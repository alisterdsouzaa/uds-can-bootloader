# OS Port Guide: `ti_generic` (TI Eval Board Template)

## 1. Purpose
This is a **compiling template port** for your collaborator's TI evaluation board. Once you know the exact TI part number, customize `boards/ti_generic/` and `os/port/ti_generic/` without touching a single line in `boot/`!

## 2. Adapting to Common TI LaunchPads / EVMs

| TI Board | Core & `ARCH_FLAGS` | Flash Base & Page Size | SRAM Base | CAN IP |
| :--- | :--- | :--- | :--- | :--- |
| **LP-MSPM0G3507** | Cortex-M0+ (`-mcpu=cortex-m0plus -mthumb`) | `0x00000000`, 1 KB sectors, **8-byte + ECC writes** | `0x20200000` (32 KB) | **MCAN** (CAN-FD capable) |
| **EK-TM4C123GXL** | Cortex-M4F (`-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb`) | `0x00000000`, 1 KB pages, 4-byte writes | `0x20000000` (32 KB) | **DCAN** (CAN 2.0B) |
| **EK-TM4C1294XL** | Cortex-M4F (same as above) | `0x00000000`, 16 KB sectors, 4-byte writes | `0x20000000` (256 KB) | **DCAN** |
| **LP-AM2634** | Cortex-R5F (requires TI ARM Clang or `arm-none-eabi-gcc -mcpu=cortex-r5`) | External QSPI Flash (`0x60000000`) | `0x70000000` | **MCAN** |

*(Note: If the board is a **TMS570** Cortex-R Big-Endian Hercules board, `shared/include/platform_types.h` and `img_header.h` already use explicit byte-by-byte Little-Endian decoding so `boot/` still works without changes!)*

## 3. Step-by-Step Bring-Up Checklist
1. **Update Memory Map:** Edit `boards/ti_generic/board.mk`, `board_cfg.h`, `boot.ld`, and `app.ld` with exact Flash/SRAM addresses from the TI datasheet.
2. **Step 1 & 2 — Clock & 1 ms SysTick:** Configure TI clock tree + 1 ms `SysTick_Handler`.
3. **Step 3 — GPIO & CAN Pins:** Configure LED + CAN TX/RX mux (remember external 3.3V CAN transceiver + 120 Ω termination if the LaunchPad doesn't include one).
4. **Step 4 — CAN TX/RX:** Wire up MCAN or DCAN at **500 kbps** (matching the STM32 board!) and dispatch received frames to `s_can_cb()`.
5. **Step 5 — Flash Erase & Program:** Implement `os_storage_erase()` / `os_storage_write()` using TI's Flash controller (e.g., `FLASHCTL` on MSPM0 or `FMA`/`FMD`/`FMC` on TM4C). Enforce `BOARD_FLASH_WRITE_ALIGN` (especially 8-byte ECC writes on MSPM0!).
6. **Step 6 — Persistent NVM:** Optionally back `OS_SD_NVM` with TM4C's built-in 2 KB EEPROM or a dedicated Flash sector.
7. **Step 7 — Watchdog:** Wire `os_sys_watchdog_kick()`.

## 4. Build Command
```bash
mingw32-make BOARD=ti_generic WARN_LEVEL=3 all
```
