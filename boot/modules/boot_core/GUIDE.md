# Module Guide: `boot_core` (Bootloader State Machine & App Validation)

## 1. Purpose & Responsibilities
`boot_core` orchestrates startup:
- Inspects the shared `OS_SD_HANDOVER` mailbox across resets.
- Sends deferred UDS positive responses (`0x50 01`, `0x50 02`, `0x51 01`) after software resets.
- Runs the `BOOT_STAY_IN_BOOT_MS` (50 ms) listening window for `0x31 01 02 00`.
- Validates the signed application image (header CRC + streaming image CRC-32 + MCU entry plausibility).
- Jumps cleanly to the application — or stays in UDS mode if no valid application exists.

**Must NOT touch:** MCU registers, VTOR, MSP, or raw Flash pointers (`os_sys_jump_to_app()` and `os_storage_read()` handle all hardware details).

## 2. State Machine
```text
             ┌──(HANDOVER: ENTER_PROG / STAY_IN_BOOT)──────────────────┐
             │                                                          v
BOOT_INIT ───┴──(normal / deferred resp)──> WAIT_STAY_IN_BOOT ──(0x31 01 02 00)──> RUNNING_UDS
                                                   │                                    ▲
                                            (50 ms elapsed)                             │
                                                   v                                    │
                                               CHECK_APP ──(invalid/erased)─────────────┘
                                                   │
                                                (valid)
                                                   v
                                              JUMP_TO_APP -> os_sys_jump_to_app()
```

## 3. Step-by-Step Implementation Checklist
1. **Step 1 (`boot_core_init`):** Read `OS_SD_HANDOVER`. If `handover_is_valid(&rec)`, **clear `OS_SD_HANDOVER` immediately**, then handle `ENTER_PROG_SESSION`, `STAY_IN_BOOT`, `DEFERRED_ECU_RESET`, or `DEFERRED_DEFAULT_SESSION`.
2. **Step 2 (`boot_core_tick_1ms`):** Decrement `s_stay_in_boot_ms` while in `WAIT_STAY_IN_BOOT`.
3. **Step 3 (`boot_core_runnable_idle`):** Implement the state transitions shown in the diagram above. Wait for `!iso_tp_is_tx_busy()` before leaving `WAIT_STAY_IN_BOOT` so any deferred response finishes transmitting!
4. **Step 4 (`boot_core_validate_app`):**
   - Read 128 B from `OS_SD_APP_HEADER`.
   - `img_header_validate_raw(raw, &hdr)`.
   - Verify `[start_addr, image_len)` lies inside the default LBT block and `offset + image_len <= block->length - 32U` (ends before the 32-byte startup signature slot).
   - Stream `OS_SD_FLASH_APP` in 256-byte chunks through `crc32_update()` and match `hdr.startup.image_crc32`.
   - Call `os_sys_validate_app_entry(hdr.startup.start_addr, hdr.startup.image_len)`.
5. **Step 5 (`boot_core_prepare_deferred_reset`):** Seal `handover_record_t`, write to `OS_SD_HANDOVER`, call `uds_core_schedule_reset(UDS_DELAYED_RESET_MS)`.

## 4. Critical Safety Pitfall: Always Clear Handover RAM Before Acting!
If you leave `HANDOVER_CMD_ENTER_PROG_SESSION` in `.handover` RAM and a watchdog reset occurs, the ECU would be trapped in Programming Session forever. Always wipe `OS_SD_HANDOVER` as soon as you copy it into a local stack variable!

## 5. How to Test
```bash
mingw32-make BOARD=host_sim test
```
Test all 4 startup scenarios in `host_sim`:
1. Blank App Flash -> stays in `BOOT_STATE_RUNNING_UDS`.
2. Valid signed App -> after 50 ms calls `os_sys_jump_to_app(BOARD_APP_START_ADDR)`.
3. Valid App + `0x31 01 02 00` within 50 ms -> stays in `BOOT_STATE_RUNNING_UDS`.
4. Valid App + `HANDOVER_CMD_ENTER_PROG_SESSION` -> enters `UDS_SESSION_PROGRAMMING` and transmits `0x50 02 <P2> <P2*>`.
