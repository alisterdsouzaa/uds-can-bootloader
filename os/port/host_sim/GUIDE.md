# OS Port Guide: `host_sim` (PC Host Simulator)

## 1. Purpose
`host_sim` is a **complete, ready-to-use PC implementation** of `os_api.h` so you and your collaborator can implement and test 100% of `boot/` without plugging in an STM32 or TI board.

## 2. What It Simulates Realistically
- **NOR Flash physics (`OS_SD_FLASH_APP`):** Erase fills with `0xFF`; write applies bitwise AND (`buf[i] &= src[i]`) and enforces `write_align_bytes` alignment — catching bugs where code forgets to erase before writing!
- **Read-only Boot Header (`OS_SD_BOOT_HEADER`):** Rejects writes with `RC_ERR_UNSUPPORTED`.
- **Shared App Header (`OS_SD_APP_HEADER`):** Aliased to the last 128 bytes of `s_app_flash`, exactly like real Flash.
- **Software Reset Survival (`host_sim_soft_reset()`):** Clears tick and CAN queues while preserving Flash, NVM, and Handover RAM — letting you unit-test deferred `0x50 01` / `0x51 01` and App->Boot `0x10 02` handovers!
- **Deterministic Clock (`host_sim_advance_ms()`):** Test 50 ms Stay-in-Boot, 150 ms ISO-TP `N_Bs`/`N_Cr` timeouts, 5000 ms UDS `S3` timeout, and 10 s SecurityAccess lockouts in microseconds.

## 3. Optional Challenge
Later, you can add a second host backend using **Linux SocketCAN (`vcan0`)** or **Python virtual CAN** over UDP so you can run `tools/uds_flasher.py` directly against the PC-compiled bootloader binary!
