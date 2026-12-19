# Module Guide: `uds_services` (ISO 14229-1 Diagnostic Services)

## 1. Purpose & Responsibilities
Implements the 12 standard bootloader UDS services registered into `uds_core`:

| SID | Service | Allowed Sessions | Security Required |
| :-: | :--- | :--- | :--- |
| `0x10` | DiagnosticSessionControl | All (`0x02` forbidden from Default) | `0x02` requires Extended + L1 |
| `0x11` | ECUReset (`0x01`) | Extended, Programming | L1 (Ext) / L11 (Prog) |
| `0x22` | ReadDataByIdentifier | All (single & multi-DID) | None |
| `0x27` | SecurityAccess | Extended (`01/02`), Programming (`11/12`) | — |
| `0x28` | CommunicationControl | Extended, Programming | L1 / L11 |
| `0x2E` | WriteDataByIdentifier (`0xF15A`) | Programming | L11 |
| `0x31` | RoutineControl | `0x0200` All; `0x0203` Ext/Prog; Flash RIDs Prog | Flash RIDs require L11 |
| `0x34` | RequestDownload | Programming | L11 |
| `0x36` | TransferData | Programming | L11 |
| `0x37` | RequestTransferExit | Programming | L11 |
| `0x3E` | TesterPresent (`0x00`) | All | None |
| `0x85` | ControlDTCSetting (`0x01/0x02`) | Extended, Programming | L1 / L11 |

## 2. Standard ISO 14229-1 NRC Check Order (Inside Every Handler!)
Always validate in this exact order so testers receive the expected NRC:
1. **Minimum / exact message length** → `NRC 0x13` (`incorrectMessageLength`)
2. **Service supported in active session?** → `NRC 0x7F` (`serviceNotSupportedInActiveSession`)
3. **Sub-function supported at all?** → `NRC 0x12` (`subFunctionNotSupported`)
4. **Sub-function supported in active session?** → `NRC 0x7E` (`subFunctionNotSupportedInActiveSession`)
5. **Security unlocked at required level?** → `NRC 0x33` (`securityAccessDenied`)
6. **Data identifier / range / parameter validity** → `NRC 0x31` (`requestOutOfRange`) / `0x22` / `0x24`

## 3. Reading Software IDs & Versions (`0x22`) the Right Way
Never hardcode build timestamps or rely on blank NVM for software versions!
- **`0xF103`, `0xF180`** → `os_storage_read(OS_SD_BOOT_HEADER, raw, 0, 128)` → validate with `img_header_validate_raw()` → return `[0x01, build_time[0..15]]` (or 16 zero bytes if unsigned).
- **`0xF109`, `0xF10A`** → same Boot header → `[0x01, img_version_to_uds_be(&hdr.version)]`.
- **`0xF181`, `0xF189`** → same from `OS_SD_APP_HEADER`!
- **`0xF15B`** (Fingerprint) → `os_storage_read(OS_SD_NVM, buf, BOOT_NVM_OFF_FINGERPRINT, 16)` (sanitize erased `0xFF -> 0x00`).

## 4. Step-by-Step Implementation Checklist
Follow `TODO(step 1)` through `TODO(step 12)` in `src/uds_services.c`. Start with `0x3E`, `0x10`, and `0x22` first — once those three work, you can talk to your bootloader from any CAN tool!

## 5. Common Pitfalls
- **SuppressPositiveResponse Bit (`0x80`):** Always mask `sub = req[1] & 0x7FU` before switching on sub-function, and suppress **only positive responses** (NEVER suppress negative responses because of bit 7!).
- **Multi-DID `0x22`:** Copy or read DIDs carefully from `req[]` into separate `resp[]` so you never overwrite unread request bytes; check `max_len` before writing each DID (`NRC 0x14`).
- **Session Transitions Always Lock Security:** Every `0x10` transition (even re-entering the same session!) MUST call `uds_security_lock()` and `uds_transfer_init()`.

## 6. How to Test
```bash
mingw32-make BOARD=host_sim test
```
See `tests/test_uds_services.c` for session transitions, `0x22` single/multi-DID reads, `0x27` unlock flow, read-only `0x2E` rejection (`0x31`), and suppress-bit checks.
