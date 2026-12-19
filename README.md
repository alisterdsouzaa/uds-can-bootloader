# open-uds-boot

A **modular, hardware-independent UDS (ISO 14229-1) Bootloader + Cooperative OS/HAL + Minimal Application** built from scratch in C11 for embedded systems learning and multi-MCU collaboration.

```mermaid
flowchart TB
    BOOT["boot/ — 100% MCU-Independent UDS & ISO-TP Bootloader"]
    APP["app/ — Minimal Plug-and-Play Demo Application"]
    SHARED["shared/ — Pure C11 Binary Contracts (CRC-32, 128B Header, Handover RAM)"]
    OS["os/include/os_api.h — Thin Cooperative OS & Hardware Boundary"]
    SIM["boards/host_sim<br/>PC Simulator + Unit Tests"]
    STM["boards/stm32_f446re<br/>STM32 Nucleo-F446RE"]
    TI["boards/ti_generic<br/>TI Eval Board Template"]

    BOOT --> SHARED
    APP --> SHARED
    BOOT --> OS
    APP --> OS
    OS --> SIM
    OS --> STM
    OS --> TI
```

## Project Goals

1. **Zero Hardware Dependency in the Bootloader:** `boot/` and `shared/` never include MCU, CMSIS, or vendor HAL headers (enforced automatically by `tools/check_isolation.py` and CI).
2. **Multi-Board Out of the Box:**
   - `BOARD=host_sim` — PC simulator (virtual NOR Flash, virtual NVM, virtual CAN) for instant unit & end-to-end testing without hardware.
   - `BOARD=stm32_f446re` — STM32 Nucleo-F446RE (Cortex-M4F, 512 KB Flash, 128 KB SRAM).
   - `BOARD=ti_generic` — Clean template port for a TI ARM Cortex-M LaunchPad/EVM.
3. **Plug-and-Play Application:** Any application only needs to link with `app.ld`, sign post-build with `tools/img_sign.py`, and trigger reprogramming via the shared no-init Handover RAM mailbox.
4. **Learn-by-Building Guides:** Every module includes its own `GUIDE.md` with ISO 14229-1 / ISO 15765-2 notes, state diagrams, numbered `TODO(step N)` checklists, pitfalls, and unit tests.

## Quick Start (New PC / New Developer)

New to this repository? Start with the full setup guide: **[docs/GETTING_STARTED.md](./docs/GETTING_STARTED.md)**.

```bash
# 1. Verify zero hardware dependencies in boot/ and shared/
mingw32-make check-isolation         # Windows (or `make` on Linux/macOS)

# 2. Verify the open-source post-build image signer
python tools/img_sign.py --self-test

# 3. Build & run unit tests on the PC simulator (strict -Werror)
mingw32-make BOARD=host_sim WARN_LEVEL=3 all test

# 4. Cross-compile & sign for STM32 Nucleo-F446RE
mingw32-make BOARD=stm32_f446re WARN_LEVEL=3 all

# 5. Cross-compile & sign for TI board port
mingw32-make BOARD=ti_generic WARN_LEVEL=3 all

# Optional: if arm-none-eabi-gcc is not on PATH:
mingw32-make BOARD=stm32_f446re ARM_TOOLCHAIN_DIR=/path/to/gcc/bin all
```

## Documentation

| Document | What It Covers |
| :--- | :--- |
| [docs/GETTING_STARTED.md](./docs/GETTING_STARTED.md) | New-PC tool installation (Windows/Linux/macOS), first 10 minutes, CAN bench wiring diagram, troubleshooting |
| [docs/ARCHITECTURE.md](./docs/ARCHITECTURE.md) | Visual Mermaid diagrams of layers, scheduler data flow, STM32 vs TI memory maps, 128 B header, FSM & UDS sequences |
| [docs/LEARNING_ROADMAP.md](./docs/LEARNING_ROADMAP.md) | Ordered step-by-step roadmap to implement every module and unlock its unit tests |
| [docs/COLLABORATION_GUIDE.md](./docs/COLLABORATION_GUIDE.md) | How two collaborators (STM32F446RE + TI Eval Board) split modules & use PRs/CI with zero merge conflicts |

## Per-Module Implementation Guides

| Layer | Module | Guide |
| :--- | :--- | :--- |
| Shared | Data types, CRC-32, 128B Image Header, Handover Mailbox | [shared/GUIDE.md](./shared/GUIDE.md) |
| OS / HAL | Cooperative Scheduler & Unified Device API | [os/GUIDE.md](./os/GUIDE.md) |
| OS Port | PC Host Simulator (`host_sim`) | [os/port/host_sim/GUIDE.md](./os/port/host_sim/GUIDE.md) |
| OS Port | STM32F446RE (`stm32_f446re`) | [os/port/stm32_f446re/GUIDE.md](./os/port/stm32_f446re/GUIDE.md) |
| OS Port | TI Eval Board Template (`ti_generic`) | [os/port/ti_generic/GUIDE.md](./os/port/ti_generic/GUIDE.md) |
| Bootloader | Logical Block Table (`lbt`) | [boot/modules/lbt/GUIDE.md](./boot/modules/lbt/GUIDE.md) |
| Bootloader | ISO-TP Transport Layer (`iso_tp`, ISO 15765-2) | [boot/modules/iso_tp/GUIDE.md](./boot/modules/iso_tp/GUIDE.md) |
| Bootloader | UDS Core Server & Session Manager (`uds_core`) | [boot/modules/uds_core/GUIDE.md](./boot/modules/uds_core/GUIDE.md) |
| Bootloader | UDS Security Access (`uds_security`, `0x27`) | [boot/modules/uds_security/GUIDE.md](./boot/modules/uds_security/GUIDE.md) |
| Bootloader | UDS Diagnostic Services (`uds_services`) | [boot/modules/uds_services/GUIDE.md](./boot/modules/uds_services/GUIDE.md) |
| Bootloader | UDS Flash Download (`uds_transfer`, `0x34`/`0x36`/`0x37`) | [boot/modules/uds_transfer/GUIDE.md](./boot/modules/uds_transfer/GUIDE.md) |
| Bootloader | Bootloader FSM & App Validation (`boot_core`) | [boot/modules/boot_core/GUIDE.md](./boot/modules/boot_core/GUIDE.md) |
| Application | Minimal Plug-and-Play Demo App (`app`) | [app/GUIDE.md](./app/GUIDE.md) |
| Tooling | Post-Build Signer, Size Report, UDS Flasher (`tools`) | [tools/GUIDE.md](./tools/GUIDE.md) |
| Tests | Host Unit & End-to-End Test Suite (`tests`) | [tests/GUIDE.md](./tests/GUIDE.md) |

---

## Author

**Alister D'souza** — <alisterdsouzaa@outlook.com>
