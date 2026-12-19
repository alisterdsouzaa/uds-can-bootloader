# Module Guide: `os/` (Cooperative OS & Hardware Abstraction Layer)

## 1. Purpose & Responsibilities
`os/` is the **only layer allowed to touch MCU hardware**. It compiles into `libos.a` + `os_main.o` for whichever `BOARD=` is selected (`host_sim`, `stm32_f446re`, `ti_generic`, or any future board).

It owns:
1. **`main()` and the Cooperative Scheduler** (`common/os_scheduler.c`, `common/os_main.c`) — calls `os_app_init()`, `os_app_runnable_1ms()`, and `os_app_runnable_idle()`.
2. **Unified CAN API (`include/os_can.h`)** — shields upper layers from STM32 bxCAN vs. TI MCAN/DCAN vs. PC virtual CAN queues.
3. **Unified Storage Device API (`include/os_storage.h`)** — shields upper layers from Flash sector layouts, write alignments, SPI EEPROM, and Handover RAM.
4. **System Control (`include/os_api.h`)** — millisecond tick, software reset, app entry validation, safe app jump, watchdog, status LED.

## 2. Why Cooperative Scheduling Fits a Bootloader
Bootloaders don't need an RTOS with preemption, mutexes, and per-task stacks:
- Interrupts (SysTick, CAN RX) stay tiny: SysTick only increments a `volatile uint32_t` tick counter; CAN RX ISR only pushes into a lock-free ring buffer.
- `os_port_poll()` drains the CAN RX ring buffer in main-loop context and invokes the registered `os_can_rx_cb_t`.
- `os_scheduler_step()` invokes `os_app_runnable_1ms()` once per elapsed millisecond, then `os_app_runnable_idle()`.
- Result: **zero race conditions** inside ISO-TP / UDS / Flash state machines and minimal RAM/Flash footprint.

## 3. Porting to Any New MCU
To add a new board `<my_board>`:
1. Create `boards/<my_board>/` with `board.mk`, `board_cfg.h`, `boot.ld`, `app.ld`.
2. Create `os/port/<my_board>/src/` implementing every function declared in `os_api.h`, `os_can.h`, and `os_storage.h`.
3. Run `make BOARD=<my_board> all` — zero edits required in `boot/` or `app/`!

See the individual port guides:
- [port/host_sim/GUIDE.md](./port/host_sim/GUIDE.md)
- [port/stm32_f446re/GUIDE.md](./port/stm32_f446re/GUIDE.md)
- [port/ti_generic/GUIDE.md](./port/ti_generic/GUIDE.md)
