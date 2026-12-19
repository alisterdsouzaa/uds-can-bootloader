# OS Port Guide: `stm32_f446re` (STM32 Nucleo-F446RE)

## 1. Hardware Specs (Reference Manual RM0390)
- **MCU:** STM32F446RET6 (ARM Cortex-M4F, up to 180 MHz, APB1 max 45 MHz)
- **Flash (512 KB @ `0x08000000`, non-uniform sectors!):**
  - Sectors 0–3: 4 × 16 KB = 64 KB (`0x08000000`–`0x0800FFFF`) → **Bootloader**
  - Sector 4: 1 × 64 KB (`0x08010000`–`0x0801FFFF`) → **Application**
  - Sectors 5–7: 3 × 128 KB (`0x08020000`–`0x0807FFFF`) → **Application**
- **SRAM (128 KB @ `0x20000000`):**
  - `0x20000000`–`0x2001FEFF`: Stack, `.data`, `.bss`
  - `0x2001FF00`–`0x2001FFFF`: `.handover` (`NOLOAD`, 256 B)
- **CAN:** `CAN1` (bxCAN on APB1). *Note: Nucleo-F446RE has NO onboard CAN transceiver — wire `PB8` (CAN1_RX, AF9) and `PB9` (CAN1_TX, AF9) to a 3.3V transceiver (e.g., SN65HVD230) with 120 Ω bus termination!*

## 2. Already Implemented in the Skeleton
- `stm32_startup.c`: `.data` copy, `.bss` zero (leaving `.handover` untouched), Cortex-M4 FPU enable (`CPACR`).
- `stm32_port.c`: `os_sys_reset()`, `os_sys_validate_app_entry()`, `os_sys_jump_to_app()` (full Cortex-M core quiescing + VTOR + MSP switch), memory-mapped Flash reads, and Handover RAM reads/writes.

## 3. Step-by-Step Bring-Up Checklist
1. **Step 1 — RCC Clock (`os_port_init`):**
   - Start with HSI (16 MHz) for simplest bring-up, or configure PLL to 90/180 MHz (remember Flash wait states `FLASH->ACR`!).
2. **Step 2 — 1 ms SysTick (`os_port_init`):**
   - Set `CM4_SYST_RVR = (SYSCLK_HZ / 1000U) - 1U`, clear `CVR`, set `CSR = 0x07U`.
   - Verify with Step 3 LED blink at 1 Hz!
3. **Step 3 — GPIO LED & bxCAN Pins (`os_port_init`, `os_led_set`):**
   - Enable `GPIOA` + `GPIOB` + `CAN1` clocks in `RCC->AHB1ENR` / `RCC->APB1ENR`.
   - Configure `PA5` as push-pull output (`LD2` LED on Nucleo).
   - Configure `PB8`/`PB9` as Alternate Function `AF9` (`CAN1_RX` / `CAN1_TX`).
4. **Step 4 — bxCAN1 TX/RX (`os_can_transmit`, `os_port_poll`):**
   - Enter CAN init mode (`CAN1->MCR |= INRQ`), wait `INAK`, configure 500 kbps `CAN1->BTR` (e.g., for 16 MHz APB1: Prescaler=2, TS1=13, TS2=2 → 16/(2*(1+13+2)) = 500 kbps), leave init mode.
   - Configure Filter Bank 0 (accept physical + functional UDS CAN IDs into FIFO 0).
   - In `os_port_poll()`, check `CAN1->RF0R & 0x3U`, unpack `sFIFOMailBox[0]`, release FIFO (`RFOM0`), and call `s_can_cb()`.
5. **Step 5 — Internal Flash Erase & Program (`os_storage_erase`, `os_storage_write`):**
   - Unlock `FLASH->KEYR` with `0x45670123`, then `0xCDEF89AB`.
   - Check `FLASH->SR & BSY` before/after every operation and clear sticky error flags (`EOP`, `OPERR`, `WRPERR`, `PGAERR`, `PGPERR`, `PGSERR`).
   - Map `[offset, offset + len)` onto Sectors 4..7 — **hard-reject any address < `0x08010000`** so the bootloader can never erase itself!
   - Program 32-bit words (`PSIZE = 0b10`, `PG = 1`), then re-lock (`FLASH->CR |= LOCK`).
6. **Step 6 — Persistent NVM (Optional):**
   - Keep `s_nvm_ram` during initial testing; later connect an external SPI/I2C EEPROM or dedicate a Flash sector.
7. **Step 7 — Watchdog (`os_sys_watchdog_kick`):**
   - Enable IWDG only after Flash erase works (remember erasing a 128 KB STM32F4 sector can take up to ~1–2 seconds!).

## 4. Pitfalls on STM32F446RE
- **Flash Erase Latency:** Erasing a 128 KB sector takes up to ~1–2 s — send UDS `NRC 0x78` (ResponsePending) BEFORE starting `os_storage_erase()`!
- **CAN1 Clock Needed Even for CAN2:** Always enable `CAN1` clock in `RCC->APB1ENR`.
- **Linker Script Match:** Always flash `boot_signed.hex` (not `boot.hex`) so `.boot_header` at `0x0800FF80` is valid.

## 5. Build Command
```bash
mingw32-make BOARD=stm32_f446re WARN_LEVEL=3 all
```
