# Module Guide: `tests/` (PC Host Unit & Integration Test Suite)

## 1. Purpose
Lets you test **every single bootloader module on your PC in < 1 second** using `BOARD=host_sim` — no STM32, no TI board, and no CAN hardware required!

## 2. How to Use While Learning
Open `tests/test_config.h`. As you finish implementing each module from `docs/LEARNING_ROADMAP.md`, flip its flag from `0` to `1` and run:

```bash
mingw32-make BOARD=host_sim test
```

Or enable a single suite on the fly from the command line:
```bash
mingw32-make BOARD=host_sim test TEST_FLAGS=-DTEST_ENABLE_LBT=1
```

## 3. Expanding Coverage
Add your own test cases as you go — great candidates to add:
- ISO-TP `N_Cr` / `N_Bs` timeout aborts & wrong sequence-number aborts
- SecurityAccess 3× invalid key lockout (`0x35`, `0x35`, `0x36`, `0x37`, then unlock after 10,000 ms)
- Multi-DID `0x22` response exceeding buffer (`NRC 0x14`)
- `boot_core` Stay-in-Boot (`0x31 01 02 00`) during the 50 ms startup window
- Full `app_main.c` `0x10 02` -> `host_sim_soft_reset()` -> `boot_core_init()` deferred `0x50 02` handover test!
