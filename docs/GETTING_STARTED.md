# Getting Started & New Developer Onboarding Guide

Welcome to **open-uds-boot**! This guide covers everything you need to go from a **brand-new PC** (Windows, Linux, or macOS) to building, testing, signing, and contributing to the project.

---

## 1. What Is This Project & What Are Its Goals?

**open-uds-boot** is a clean-room, open-source learning & collaboration project for building an **automotive-grade UDS (ISO 14229-1) + ISO-TP (ISO 15765-2) Bootloader** paired with a **thin Cooperative OS/HAL**.

### Core Goals
1. **Zero Hardware Dependency in the Bootloader:**
   The entire bootloader (`boot/`) and binary contracts (`shared/`) are pure C11. They never include CMSIS, STM32 HAL, TI DriverLib, or MCU registers.
2. **True Multi-MCU Portability:**
   Two developers on completely different silicon (**STM32 Nucleo-F446RE** and a **TI Eval Board**) share 100% of `boot/`, `app/`, `tools/`, and `tests/`. Swapping MCUs only touches `boards/<board>/` and `os/port/<board>/`.
3. **Plug-and-Play Application Model:**
   Any application works with this bootloader with only three lightweight rules: link with `app.ld`, sign post-build with `tools/img_sign.py`, and write a handover record before resetting on `0x10 02`.
4. **Learn Without Hardware First:**
   A built-in PC simulator (`BOARD=host_sim`) models NOR Flash physics (1→0 bit programming, alignment errors, read-only boot header), virtual CAN queues, deterministic 1 ms ticks, and software-reset RAM survival — so you can implement and unit-test every UDS/ISO-TP module in under 1 second on your laptop.
5. **Every Module Has Its Own Implementation Guide:**
   Each module ships with clean headers, compiling `TODO(step N)` stubs, starter unit tests, and a dedicated `GUIDE.md` explaining the ISO specification, pitfalls, and test steps.

---

## 2. Prerequisites (Setting Up a Brand-New PC)

### Required Tools

| Tool | Minimum Version | Why It Is Needed |
| :--- | :--- | :--- |
| **Git** | 2.30+ | Version control, branching, PR workflow |
| **Python** | 3.10+ | Post-build image signer (`img_sign.py`), size report, isolation guard, UDS flasher |
| **Native GCC + GNU Make** | GCC 11+, Make 4.2+ | Building & running `BOARD=host_sim` and unit tests on your PC |
| **Arm GNU Toolchain** (`arm-none-eabi-gcc`) | 10.3+ (12/13/14 recommended) | Cross-compiling & linking for `stm32_f446re` and `ti_generic` |

### Optional Tools (Only When Moving to Real Hardware)

| Tool | Purpose |
| :--- | :--- |
| **STM32CubeProgrammer** or **OpenOCD / ST-Link** | Flashing initial `boot_signed.hex` onto Nucleo-F446RE via ST-Link |
| **TI UniFlash** or **Code Composer Studio** | Flashing initial `boot_signed.hex` onto TI LaunchPad via XDS110 |
| **Python packages (`python-can`, `can-isotp`)** | Running `tools/uds_flasher.py` over a USB-to-CAN adapter |
| **VS Code** + *C/C++*, *Makefile Tools*, *Markdown Preview Mermaid Support* | Recommended editor & diagram viewer |

---

### Installation Instructions by OS

#### Windows 10 / 11 (PowerShell — `winget`)
```powershell
# 1. Git & Python
winget install Git.Git
winget install Python.Python.3.12

# 2. Native GCC + GNU Make (WinLibs MinGW-w64 provides gcc + mingw32-make)
winget install BrechtSanders.WinLibs.POSIX.UCRT

# 3. Arm GNU Toolchain (arm-none-eabi-gcc, objcopy, size)
winget install Arm.GnuArmEmbeddedToolchain
```
*(Close and reopen your terminal after installing so `PATH` updates take effect!)*

#### Ubuntu / Debian Linux (or WSL2)
```bash
sudo apt-get update
sudo apt-get install -y git build-essential python3 gcc-arm-none-eabi binutils-arm-none-eabi
```

#### macOS (Homebrew)
```bash
brew install git python make gcc
brew install --cask gcc-arm-embedded
```

---

### Verify Your Environment (Run Before Cloning/Building)

```bash
git --version
python --version                 # or python3 --version on Linux/macOS
gcc --version
mingw32-make --version           # Windows (or `make --version` on Linux/macOS)
arm-none-eabi-gcc --version
```

> **Tip:** If `arm-none-eabi-gcc` is installed in a custom folder (e.g., inside STM32CubeIDE or a standalone archive) instead of `PATH`, you do **not** need to edit any Makefile — just pass:
> ```bash
> mingw32-make BOARD=stm32_f446re ARM_TOOLCHAIN_DIR="C:/path/to/gcc/bin" all
> ```

---

## 3. Your First 10 Minutes with the Repository

*(On Linux/macOS replace `mingw32-make` with `make`.)*

```bash
# 1. Clone the repository
git clone https://github.com/<your-username>/open-uds-boot.git
cd open-uds-boot

# 2. Check that boot/ and shared/ have zero hardware dependencies
mingw32-make check-isolation

# 3. Verify the open-source post-build image signer
python tools/img_sign.py --self-test

# 4. Build & run unit tests on the PC simulator (strict -Werror mode)
mingw32-make BOARD=host_sim WARN_LEVEL=3 all test

# 5. Cross-compile & sign Bootloader + Demo App for STM32F446RE
mingw32-make BOARD=stm32_f446re WARN_LEVEL=3 all

# 6. Cross-compile & sign Bootloader + Demo App for TI template board
mingw32-make BOARD=ti_generic WARN_LEVEL=3 all
```

### Expected Output Summary
- `[check_isolation] PASSED`
- `[img_sign] Self-test PASSED`
- Host test suite: `6 passed, 0 failed, 4 pending TODO suite(s)`
- Signed outputs generated and verified under:
  - `build/stm32_f446re/boot/boot_signed.hex` & `boot_signed.bin`
  - `build/stm32_f446re/app/app_signed.hex` & `app_signed.bin`
  - `build/ti_generic/boot/boot_signed.hex` & `boot_signed.bin`
  - `build/ti_generic/app/app_signed.hex` & `app_signed.bin`

---

## 4. How to Work on Modules (Development Workflow)

```mermaid
flowchart LR
    A[Pick next module from<br/>LEARNING_ROADMAP.md] --> B[Create feature branch<br/>git checkout -b feat/module]
    B --> C[Read module's GUIDE.md<br/>Spec + FSM + Pitfalls]
    C --> D[Implement TODO step N<br/>in module's .c file]
    D --> E[Enable TEST_ENABLE_* = 1<br/>in tests/test_config.h]
    E --> F[Run host_sim tests &<br/>cross-compile all boards]
    F -->|Fails| D
    F -->|All Pass + Isolation OK| G[Open PR on GitHub<br/>CI checks all 3 boards!]
```

### Walkthrough: Implementing Your Very First Module (`lbt`)
1. Create a branch:
   ```bash
   git checkout -b feat/lbt
   ```
2. Open and read [boot/modules/lbt/GUIDE.md](../boot/modules/lbt/GUIDE.md).
3. Open [boot/modules/lbt/src/lbt.c](../boot/modules/lbt/src/lbt.c) and implement `TODO(step 1)` through `TODO(step 5)`.
4. Open [tests/test_config.h](../tests/test_config.h) and flip:
   ```c
   #define TEST_ENABLE_LBT 1
   ```
5. Run the test suite and multi-board checks:
   ```bash
   mingw32-make check-isolation
   mingw32-make BOARD=host_sim WARN_LEVEL=3 test
   mingw32-make BOARD=stm32_f446re WARN_LEVEL=3 all
   mingw32-make BOARD=ti_generic WARN_LEVEL=3 all
   ```
6. Commit and push your branch, then open a Pull Request for your collaborator to review!

---

## 5. Hardware Lab Setup (When Ready for Real Boards)

Neither the **STM32 Nucleo-F446RE** nor most **TI LaunchPads** include an onboard CAN physical transceiver. Wire a 3.3V CAN transceiver breakout (e.g., `SN65HVD230`) to each board:

```mermaid
flowchart LR
    subgraph PC["Host PC (uds_flasher.py)"]
        USB["USB-to-CAN Adapter<br/>(CANable / PCAN / Peak)<br/>500 kbps"]
    end

    subgraph BUS["CAN Bus (Twisted Pair CANH / CANL)"]
        R1["120 Ω<br/>Term"] --- NODE_A --- NODE_B --- R2["120 Ω<br/>Term"]
    end

    subgraph STM["STM32 Nucleo-F446RE"]
        TXRX_A["3.3V CAN Transceiver<br/>(SN65HVD230)"]
        MCU_A["STM32F446RE<br/>PB9 = CAN1_TX (AF9)<br/>PB8 = CAN1_RX (AF9)"]
        MCU_A <--> TXRX_A
    end

    subgraph TI["TI Eval Board (LaunchPad)"]
        TXRX_B["3.3V CAN Transceiver<br/>(SN65HVD230)"]
        MCU_B["TI MCU<br/>MCAN / DCAN TX & RX"]
        MCU_B <--> TXRX_B
    end

    USB <--> BUS
    TXRX_A <--> NODE_A((Tap A))
    TXRX_B <--> NODE_B((Tap B))
```

### Flashing Checklist on Real Hardware
1. **Always flash `boot_signed.hex` (NOT `boot.hex`)** via ST-Link / XDS110 so the 128-byte `.boot_header` is present with a valid magic word and CRC-32.
2. Connect the USB-to-CAN adapter at **500 kbps** with common **GND** and **120 Ω** termination at both ends of the bus.
3. Verify basic UDS communication with TesterPresent (`0x7E0`: `02 3E 00 AA AA AA AA AA` → expect `0x7E8`: `02 7E 00 AA AA AA AA AA`).
4. Read Boot Software ID (`0x22 F1 80`) — you should see the exact UTC build timestamp written by `tools/img_sign.py`!
5. Flash `app_signed.bin` over CAN using `tools/uds_flasher.py`.

---

## 6. Troubleshooting

| Symptom | Cause | Fix |
| :--- | :--- | :--- |
| `make` fails on Windows with weird shell errors | Another `make.exe` (e.g., older vendor make) is earlier on `PATH` | Use `mingw32-make` (GNU Make 4.x from WinLibs) |
| `arm-none-eabi-gcc: command not found` | Arm GNU Toolchain is not on `PATH` | Add its `bin` folder to `PATH` or pass `ARM_TOOLCHAIN_DIR=...` |
| `check-isolation` fails in CI | A file in `boot/` or `shared/` included an MCU/HAL header | Move the hardware access behind `os/include/os_api.h` and implement it in `os/port/<board>/` |
| Bootloader refuses to jump to Application | Flashed unsigned `app.hex` instead of `app_signed.hex`, or CRC mismatch | Always flash `app_signed.hex` / `app_signed.bin`; check offline with `python tools/img_sign.py --verify <file>` |
| No CAN response on bench | Missing 120 Ω termination, swapped CANH/CANL, missing GND, or wrong bitrate | Confirm 60 Ω measured across CANH-CANL (powered off), common GND, and 500 kbps on both sides |

---

**Author:** Alister D'souza (<alisterdsouzaa@outlook.com>)
