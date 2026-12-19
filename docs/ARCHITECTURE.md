# Architecture Overview

## 1. Layered Design & Dependency Inversion

`open-uds-boot` enforces a strict one-way dependency boundary so that the bootloader (`boot/`) is **100% MCU-independent** and can serve as a plug-and-play module for any application and any microcontroller.

```mermaid
flowchart TB
    subgraph UPPER["Hardware-Independent Firmware (Zero MCU / Vendor Includes)"]
        direction LR
        subgraph BOOT["boot/ (Plug-and-Play UDS Bootloader)"]
            BC["boot_core<br/>Boot FSM & App Validator"]
            SVC["uds_services<br/>0x10 0x11 0x22 0x27 0x28<br/>0x2E 0x31 0x34 0x36 0x37 0x3E 0x85"]
            SEC["uds_security<br/>0x27 Seed/Key + Lockout"]
            XFER["uds_transfer<br/>0x34/0x36/0x37 + Alignment"]
            UDS["uds_core<br/>Dispatcher, S3, NRC Filter"]
            TP["iso_tp<br/>ISO 15765-2 SF/FF/CF/FC"]
            LBT["lbt<br/>Logical Block Table"]
            BC --> UDS
            UDS --> TP
            UDS --> SVC
            SVC --> SEC
            SVC --> XFER
            XFER --> LBT
            BC --> LBT
        end

        subgraph APP["app/ (Minimal Demo Application)"]
            APPMAIN["app_main.c<br/>LED/CAN Heartbeat<br/>0x10 02 -> Handover -> Reset"]
        end
    end

    subgraph SHARED["shared/ (Pure C11 Binary Contracts)"]
        SH["platform_types.h (Endian Helpers) | crc32.c (IEEE CRC-32 & CRC-16)<br/>img_header.h (128 B Header) | handover.h (No-Init RAM Mailbox)"]
    end

    subgraph OSAPI["os/include/os_api.h — THE ONLY HARDWARE BOUNDARY"]
        CONTRACT["os_hooks.h (init, 1ms, idle) | os_can.h (CAN TX/RX)<br/>os_storage.h (FLASH, HEADERS, NVM, HANDOVER) | os_sys_* (tick, reset, jump)"]
    end

    subgraph PORTS["Hardware / Platform Implementations (boards/ + os/port/)"]
        direction LR
        SIM["host_sim<br/>PC Simulator<br/>Virtual NOR Flash & CAN"]
        STM["stm32_f446re<br/>STM32 Nucleo-F446RE<br/>Cortex-M4F, bxCAN, Sectors 0..7"]
        TI["ti_generic<br/>TI Eval Board<br/>Cortex-M, MCAN/DCAN, Pages"]
    end

    BOOT --> SHARED
    APP --> SHARED
    BOOT --> OSAPI
    APP --> OSAPI
    OSAPI --> SIM
    OSAPI --> STM
    OSAPI --> TI
```

**Hard Rule (verified automatically by `tools/check_isolation.py` and GitHub Actions CI):**
- `boot/` and `shared/` must **never** `#include` CMSIS, STM32 HAL, TI DriverLib/SysConfig, or raw MCU register headers.
- `boot/` must **never** cast raw Flash addresses to C pointers — all Flash, header, NVM, and handover access goes through `os_storage_*()`.

---

## 2. Cooperative Execution & Data Flow

`os/` owns `main()` and runs a deterministic cooperative loop — zero RTOS overhead and zero ISR race conditions inside ISO-TP/UDS/Flash state machines.

```mermaid
flowchart LR
    ISR_T["SysTick ISR (1 ms)<br/>s_tick_ms++"] -.-> SCHED
    ISR_C["CAN RX FIFO / ISR"] --> POLL["os_port_poll()<br/>Drain RX frames"]
    POLL --> TP["iso_tp_on_can_rx()<br/>Reassemble SF/FF/CF"]
    TP --> UDSRX["uds_core_on_rx()<br/>Queue request"]

    subgraph SCHED["os_scheduler_step() — Cooperative Main Loop"]
        direction TB
        T1["Every elapsed 1 ms:<br/>os_app_runnable_1ms()"] --> T1A["iso_tp_tick_1ms() (N_Bs/N_Cr/STmin)<br/>uds_core_tick_1ms() (S3 & delayed reset)<br/>uds_security_tick_1ms() (lockout timer)<br/>boot_core_tick_1ms() (Stay-in-Boot 50 ms)"]
        ID["Background loop:<br/>os_app_runnable_idle()"] --> IDA["uds_core_poll() -> service handler<br/>boot_core FSM -> validate/jump"]
    end

    UDSRX --> ID
    IDA --> TX["iso_tp_send() -> os_can_transmit()"]
    IDA --> STO["os_storage_read/write/erase()"]
```

---

## 3. Multi-Board Memory Maps (STM32F446RE vs. TI Eval Board)

Each board defines its own addresses in `boards/<BOARD>/board_cfg.h`, `boot.ld`, and `app.ld`. `boot/` learns addresses and write alignment dynamically through `lbt` and `os_storage_get_info()`.

```text
  STM32 Nucleo-F446RE (512 KB Flash)         TI Eval Board Template (256 KB Flash)
 ┌───────────────────────────────────┐      ┌───────────────────────────────────┐
 │ 0x0800_0000  Bootloader Code      │      │ 0x0000_0000  Bootloader Code      │
 │              (Sectors 0..3, 64KB) │      │              (64 KB)              │
 │ 0x0800_FF80  .boot_header (128 B) │      │ 0x0000_FF80  .boot_header (128 B) │
 ├───────────────────────────────────┤      ├───────────────────────────────────┤
 │ 0x0801_0000  Application Code     │      │ 0x0001_0000  Application Code     │
 │              (Sectors 4..7,448KB) │      │              (192 KB)             │
 │              • Sector 4:  64 KB   │      │              (uniform pages)      │
 │              • Sectors 5-7: 128KB │      │                                   │
 │ 0x0807_FF80  .app_header  (128 B) │      │ 0x0003_FF80  .app_header  (128 B) │
 └───────────────────────────────────┘      └───────────────────────────────────┘

  SRAM (128 KB)                              SRAM (32 KB)
 ┌───────────────────────────────────┐      ┌───────────────────────────────────┐
 │ 0x2000_0000  .data / .bss / Stack │      │ 0x2000_0000  .data / .bss / Stack │
 ├───────────────────────────────────┤      ├───────────────────────────────────┤
 │ 0x2001_FF00  .handover (256 B)    │      │ 0x2000_7F00  .handover (256 B)    │
 │              NOLOAD - survives SW │      │              NOLOAD - survives SW │
 │              reset (Magic+CRC-16) │      │              reset (Magic+CRC-16) │
 └───────────────────────────────────┘      └───────────────────────────────────┘
```

---

## 4. Partition Header Format (`img_header_t`, 128 Bytes)

Placed in the last 128 bytes of both Bootloader and Application Flash partitions (`NOLOAD` in the linker script, populated post-build by `tools/img_sign.py`):

```text
Offset  Size   Field                   Protected by
──────  ─────  ──────────────────────  ───────────────────────────────────────
0x00    16 B   build_time[16]          ┐ "YYYYMMDDTHHMMSS\0" (DIDs F103/F180/F181)
0x10     9 B   version (M.m.p.v.s)     │ Little-Endian in Flash (DIDs F109/F10A/F189)
0x19    71 B   reserved[71] (0xFF)     ┘ Covered by startup.image_crc32!
──────  ─────  ──────────────────────  ───────────────────────────────────────
0x60     4 B   startup.magic           ┐ 0xA5C3E10F
0x64     4 B   startup.start_addr      │ Vector table base address
0x68     4 B   startup.image_len       │ Bytes from start_addr up to 0x60
0x6C     4 B   startup.image_crc32     ┘ IEEE 802.3 CRC-32 over image
0x70     4 B   startup.header_crc32      IEEE 802.3 CRC-32 over 0x60..0x6F
0x74    12 B   pad[12] (0xFF)
```

---

## 5. Bootloader Startup State Machine (`boot_core`)

```mermaid
stateDiagram-v2
    [*] --> BOOT_STATE_INIT : MCU Reset

    BOOT_STATE_INIT --> BOOT_STATE_RUNNING_UDS : Handover = ENTER_PROG_SESSION<br/>(send deferred 0x50 02, clear mailbox)
    BOOT_STATE_INIT --> BOOT_STATE_RUNNING_UDS : Handover = STAY_IN_BOOT<br/>(clear mailbox)
    BOOT_STATE_INIT --> BOOT_STATE_WAIT_STAY_IN_BOOT : Cold Boot or Deferred 0x50 01 / 0x51 01<br/>(send deferred resp if any, start 50 ms timer)

    BOOT_STATE_WAIT_STAY_IN_BOOT --> BOOT_STATE_RUNNING_UDS : Received UDS 0x31 01 02 00<br/>(Stay in Boot)
    BOOT_STATE_WAIT_STAY_IN_BOOT --> BOOT_STATE_CHECK_APP : 50 ms elapsed & TX idle

    BOOT_STATE_CHECK_APP --> BOOT_STATE_JUMP_TO_APP : Header CRC + Streaming Image CRC-32<br/>+ os_sys_validate_app_entry() OK
    BOOT_STATE_CHECK_APP --> BOOT_STATE_RUNNING_UDS : App erased or corrupt<br/>(Safe fallback — never bricks ECU!)

    BOOT_STATE_JUMP_TO_APP --> [*] : os_sys_jump_to_app()<br/>(Quiesce NVIC/SysTick, VTOR, MSP, Jump)
```

---

## 6. App → Bootloader Handover & Full UDS Flashing Flow

### Reprogramming Handover Across MCU Reset

```mermaid
sequenceDiagram
    participant T as Tester (uds_flasher.py)
    participant A as Demo App (app/)
    participant H as Handover RAM (.handover)
    participant B as Bootloader (boot/)

    T->>A: 0x10 02 (Programming Session)
    A-->>T: 0x7F 10 78 (NRC ResponsePending)
    A->>H: Write HANDOVER_CMD_ENTER_PROG_SESSION + CRC-16
    A->>A: os_sys_reset() (MCU Software Reset)
    Note over A,B: SRAM .data/.bss cleared; .handover NOLOAD survives!
    B->>H: Read & verify magic + CRC-16, then CLEAR mailbox
    B->>B: Enter UDS_SESSION_PROGRAMMING (skip Stay-in-Boot)
    B-->>T: 0x50 02 [P2] [P2*] (Deferred Positive Response)
```

### Complete 13-Step UDS Firmware Download Sequence

```mermaid
sequenceDiagram
    participant T as Tester (PC)
    participant B as Bootloader (STM32 / TI / host_sim)

    T->>B: 1. 0x10 03 (Extended Session)
    B-->>T: 0x50 03 [P2] [P2*]
    T->>B: 2. 0x27 01 (RequestSeed L1) / 0x27 02 [Key]
    B-->>T: 0x67 01 [Seed] / 0x67 02 (Unlocked L1)
    T->>B: 3. 0x31 01 02 03 (Check Programming Preconditions)
    B-->>T: 0x71 01 02 03
    T->>B: 4. 0x10 02 (Programming Session)
    B-->>T: 0x50 02 [P2] [P2*]
    T->>B: 5. 0x27 11 (RequestSeed L11) / 0x27 12 [Key]
    B-->>T: 0x67 11 [Seed] / 0x67 12 (Unlocked L11)
    T->>B: 6. 0x2E F1 5A [16B Fingerprint]
    B-->>T: 0x6E F1 5A (Stored in OS_SD_NVM)
    T->>B: 7. 0x31 01 FF 00 [Addr][Size] (Erase Flash)
    B-->>T: 0x7F 31 78 (ResponsePending while erasing sectors)
    B-->>T: 0x71 01 FF 00 00 (Erase OK)
    T->>B: 8. 0x34 00 44 [Addr][Size] (RequestDownload)
    B-->>T: 0x74 20 [MaxBlockLen]
    loop Every Chunk (BSC = 1..255, 0, 1...)
        T->>B: 9. 0x36 [BSC] [Payload <= 1024 B]
        B-->>T: 0x76 [BSC]
    end
    T->>B: 10. 0x37 (RequestTransferExit)
    B-->>T: 0x77
    T->>B: 11. 0x31 01 02 02 [Addr][Len][CRC32] (CheckMemory)
    B-->>T: 0x71 01 02 02 00 (CRC Match)
    T->>B: 12. 0x31 01 FF 01 (CheckProgrammingDependencies)
    B-->>T: 0x71 01 FF 01 00 (Header + CRC + Vector OK)
    T->>B: 13. 0x11 01 (Hard Reset)
    B-->>T: 0x7F 11 78 -> Reset -> 0x51 01 -> Jumps to New App!
```

---

**Author:** Alister D'souza (<alisterdsouzaa@outlook.com>)
