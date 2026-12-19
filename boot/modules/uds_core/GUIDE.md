# Module Guide: `uds_core` (UDS Dispatcher & Session Manager)

## 1. Purpose & Responsibilities
`uds_core` sits directly on top of `iso_tp` and acts as the **UDS Protocol Server**:
- Routes incoming requests by Service ID (`req[0]`) to the registered handler table.
- Owns the active Diagnostic Session (`Default` / `Programming` / `Extended`) and the **S3 inactivity timer** (`5000 ms`).
- Enforces **ISO 14229-1 functional negative-response suppression** uniformly across all services.
- Manages **delayed ECU resets** so `NRC 0x78` (ResponsePending) finishes transmitting before `os_sys_reset()`.

**Must NOT touch:** Individual service details (`0x22` DIDs, Flash erase/write, etc.) or MCU registers.

## 2. Key ISO 14229-1 Rules
- **S3 Server Timeout (`5000 ms`):** In any non-default session (`Extended` or `Programming`), if no valid diagnostic request arrives for `5000 ms`, the server MUST automatically fall back to `Default` session and **lock SecurityAccess** (`uds_security_lock()`).
- **Functional Negative Response Suppression (ISO 14229-1 Table 5):**
  When a request arrives on the **functional broadcast CAN ID** (`0x7DF`), suppress **ONLY** these 5 NRCs:
  - `0x11` (`serviceNotSupported`)
  - `0x12` (`subFunctionNotSupported`)
  - `0x31` (`requestOutOfRange`)
  - `0x7E` (`subFunctionNotSupportedInActiveSession`)
  - `0x7F` (`serviceNotSupportedInActiveSession`)
  **NEVER suppress** `0x13` (`incorrectMessageLength`), `0x22` (`conditionsNotCorrect`), or `0x33` (`securityAccessDenied`)!
- **Watch the `0x7E` vs `0x7F` naming trap!**
  - `0x7E` = **subFunction**NotSupportedInActiveSession
  - `0x7F` = **service**NotSupportedInActiveSession
  Mixing these two up is one of the most common bugs in UDS implementations!

## 3. Step-by-Step Implementation Checklist
1. **Step 1 (`uds_core_init`):** Wire `iso_tp_init(OS_CAN_BUS_0, uds_core_on_rx)`.
2. **Step 2 (`uds_core_on_rx`):** Copy incoming reassembled payload into `s_uds.rx_buf` and set `rx_pending = true`. Handle functional `0x3E 0x80` directly so it resets `S3` without disturbing an active request.
3. **Step 3 (`uds_core_poll`):** Dispatch `req[0]` against `s_uds.table`, build `NRC 0x11` if unknown, apply `uds_core_apply_func_suppression()`, and call `iso_tp_send()` unless `UDS_RESP_SUPPRESS`.
4. **Step 4 (`uds_core_tick_1ms`):** Call `iso_tp_tick_1ms()`, run the `S3` timeout check, and execute `os_sys_reset()` once `reset_timer_ms` hits 0 and ISO-TP TX is idle.
5. **Step 5 (`uds_core_apply_func_suppression`):** Implement the exact 5-NRC switch statement above.

## 4. How to Test
```bash
mingw32-make BOARD=host_sim test
```
Verify: unknown SID returns `0x7F <SID> 0x11` physically and is suppressed functionally; `NRC 0x13` is NOT suppressed functionally; `S3` timeout returns to `Default` session after 5000 ms and locks security.
