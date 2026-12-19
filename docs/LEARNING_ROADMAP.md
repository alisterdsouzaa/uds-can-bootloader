# Learning & Implementation Roadmap

Follow this order so that **every single step compiles and can be verified immediately** on your PC (`BOARD=host_sim`) before moving to hardware.

| Step | Module | What You'll Learn | Guide | Verify Command |
| :-: | :--- | :--- | :--- | :--- |
| **0** | Skeleton & Signer | Multi-board Make build, IEEE CRC-32, post-build Flash header signing | [shared/GUIDE.md](../shared/GUIDE.md), [tools/GUIDE.md](../tools/GUIDE.md) | `make BOARD=host_sim all && python tools/img_sign.py --self-test` |
| **1** | `lbt` | Flash partition tables, overflow-safe integer range checks | [boot/modules/lbt/GUIDE.md](../boot/modules/lbt/GUIDE.md) | `make BOARD=host_sim test` |
| **2** | `iso_tp` | ISO 15765-2 framing (SF/FF/CF/FC), `N_Bs`/`N_Cr` timeouts, functional vs physical | [boot/modules/iso_tp/GUIDE.md](../boot/modules/iso_tp/GUIDE.md) | `make BOARD=host_sim test` |
| **3** | `uds_core` | UDS dispatch table, session state machine, `S3` timeout, functional NRC suppression | [boot/modules/uds_core/GUIDE.md](../boot/modules/uds_core/GUIDE.md) | `make BOARD=host_sim test` |
| **4** | `uds_security` | `0x27` Seed/Key state machine, attempt counter, lockout timer, NRC precedence | [boot/modules/uds_security/GUIDE.md](../boot/modules/uds_security/GUIDE.md) | `make BOARD=host_sim test` |
| **5** | `uds_services` | `0x10`, `0x11`, `0x22` (multi-DID + Flash headers), `0x28`, `0x2E`, `0x31`, `0x3E`, `0x85` | [boot/modules/uds_services/GUIDE.md](../boot/modules/uds_services/GUIDE.md) | `make BOARD=host_sim test` |
| **6** | `uds_transfer` | `0x34`/`0x36`/`0x37` download FSM, block sequence counter wrap, write alignment | [boot/modules/uds_transfer/GUIDE.md](../boot/modules/uds_transfer/GUIDE.md) | `make BOARD=host_sim test` |
| **7** | `boot_core` | Bootloader FSM, Stay-in-Boot window, chunked CRC-32 app validation, handover resets | [boot/modules/boot_core/GUIDE.md](../boot/modules/boot_core/GUIDE.md) | `make BOARD=host_sim test` |
| **8** | `os/port/<mcu>` | Startup, SysTick, CAN peripheral, internal Flash erase/write, Cortex-M jump | [stm32_f446re/GUIDE.md](../os/port/stm32_f446re/GUIDE.md) / [ti_generic/GUIDE.md](../os/port/ti_generic/GUIDE.md) | `make BOARD=stm32_f446re all` |
| **9** | `app` + `uds_flasher.py` | End-to-end real-hardware flashing over CAN (`boot_signed.hex` + `app_signed.bin`) | [app/GUIDE.md](../app/GUIDE.md), [tools/GUIDE.md](../tools/GUIDE.md) | Flash `app_signed.bin` over CAN! |

## Working Style Tips
- Read the module's `GUIDE.md` first before touching the `.c` file.
- Every `.c` stub contains numbered `TODO(step N)` comments that match the checklist in its `GUIDE.md`.
- Keep `WARN_LEVEL=3` (`-Werror`) passing as you go — catching signed/unsigned and narrowing conversions early saves hours of embedded debugging.
- Run `make check-isolation` before opening any PR to confirm zero MCU leakage into `boot/`.

---

**Author:** Alister D'souza (<alisterdsouzaa@outlook.com>)
