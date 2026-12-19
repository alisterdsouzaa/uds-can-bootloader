# Multi-Board Collaboration Guide (STM32F446RE + TI Eval Board)

This repository is structured so two developers using **completely different MCUs** can collaborate on one shared bootloader with **zero merge conflicts**.

## 1. Ownership Map

| Area | Owner | Rule |
| :--- | :--- | :--- |
| `boards/stm32_f446re/` & `os/port/stm32_f446re/` | **Dev A (STM32 Nucleo-F446RE)** | Owns STM32 startup, bxCAN, non-uniform Flash sectors, linker scripts |
| `boards/ti_generic/` & `os/port/ti_generic/` | **Dev B (TI Eval Board)** | Rename/customize to exact TI MCU (e.g., `ti_mspm0g3507` or `ti_tm4c123g`) |
| `os/include/` & `shared/include/` | **Both (Joint Contract)** | Freeze early; changes require review from both developers |
| `boot/modules/*`, `app/`, `tools/`, `tests/` | **Split by Module** | One developer per module branch -> PR -> other developer reviews |

## 2. Suggested Parallel Split

You never have to wait on each other's hardware because `BOARD=host_sim` runs on both PCs:

- **Developer A (STM32):**
  - `os/port/stm32_f446re/`
  - `boot/modules/iso_tp/`
  - `boot/modules/uds_transfer/`
  - `boot/modules/boot_core/`
  - `app/`
- **Developer B (TI):**
  - `os/port/ti_generic/` (adapt to exact TI board)
  - `boot/modules/lbt/`
  - `boot/modules/uds_core/`
  - `boot/modules/uds_security/`
  - `boot/modules/uds_services/`
  - `tools/uds_flasher.py`

## 3. Git Branch & PR Workflow

1. Create a focused branch per module:
   ```bash
   git checkout -b feat/iso-tp
   ```
2. Implement the module following its `GUIDE.md`, and add/enable unit tests in `tests/`.
3. Verify **all checks locally** before pushing:
   ```bash
   make check-isolation
   make BOARD=host_sim WARN_LEVEL=3 all test
   make BOARD=stm32_f446re WARN_LEVEL=3 all
   make BOARD=ti_generic WARN_LEVEL=3 all
   ```
4. Open a Pull Request into `main`. GitHub Actions (`.github/workflows/ci.yml`) automatically verifies all 3 boards + unit tests + HW isolation.
5. The other developer reviews the PR — great way for both of you to learn the entire stack!

## 4. Onboarding the Exact TI Eval Board

Once Developer B confirms the exact TI board part number:
1. Check `boards/ti_generic/board.mk` (set `-mcpu=...`, FPU flags, Flash/RAM sizes, and `SIGN_*_ADDR`).
2. Update `boards/ti_generic/board_cfg.h`, `boot.ld`, and `app.ld` with the TI datasheet Flash base (often `0x00000000`), page/sector size, and SRAM top address.
3. Follow `os/port/ti_generic/GUIDE.md` to wire up SysTick, CAN (MCAN / DCAN), internal Flash erase/program, and app jump.
4. Keep `boards/ti_generic` name or rename cleanly in a dedicated PR (updating `.github/workflows/ci.yml` matrix).

## 5. Ultimate Integration Milestone

Connect **both** the STM32F446RE and the TI board to a CAN bus (using external 3.3V CAN transceivers + 120 Ω termination) and flash both boards using the **exact same `tools/uds_flasher.py`** script!

---

**Author:** Alister D'souza (<alisterdsouzaa@outlook.com>)
