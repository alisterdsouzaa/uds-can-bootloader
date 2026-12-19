# Module Guide: `iso_tp` (ISO 15765-2 Transport Layer)

## 1. Purpose & Responsibilities
Classic CAN frames hold at most **8 bytes**, while UDS messages (like `0x36 TransferData` with 1 KB Flash blocks or multi-DID `0x22` responses) can be up to **4095 bytes**. `iso_tp` segments outgoing payloads and reassembles incoming payloads over `os_can_*`.

**Must NOT touch:** UDS SIDs/NRCs (except knowing functional vs physical addressing) or any MCU CAN registers.

## 2. ISO 15765-2 Frame Formats (Classic CAN, 8-Byte Padded)

| Frame | Byte 0 | Byte 1 | Byte 2 | Bytes 3..7 |
| :--- | :--- | :--- | :--- | :--- |
| **SF** (Single, 1..7 B) | `0x0 \| len` | Data[0] | Data[1] | Data[2..6] (unused padded with `0xAA`) |
| **FF** (First, 8..4095 B) | `0x1 \| (len >> 8)` | `len & 0xFF` | Data[0] | Data[1..5] (always 6 payload bytes, DLC=8) |
| **CF** (Consecutive) | `0x2 \| SN` (`1..F, 0..F`) | Data[0] | Data[1] | Data[2..6] (unused padded with `0xAA`) |
| **FC** (Flow Control) | `0x3 \| FS` (`0=CTS,1=WT,2=OVFLW`) | `BS` | `STmin` | Padded with `0xAA` |

## 3. State Machine
```text
          SF (<=7B) ──────────────────────────> rx_cb() -> IDLE
IDLE ──┬── FF (>7B) ──> send FC(CTS) ──> RX_CF ──(all CFs received)──> rx_cb() -> IDLE
       │                                   └──(N_Cr timeout / bad SN)──> IDLE
       └── iso_tp_send(>7B) ──> send FF ──> TX_WAIT_FC ──(FC CTS)──> TX_CF ──> IDLE
                                                └──(N_Bs timeout / OVFLW)──> IDLE
```

## 4. Step-by-Step Implementation Checklist
1. **Step 1 (`iso_tp_init`):** Call `os_can_register_rx_cb(bus, iso_tp_on_can_rx)` and return its status.
2. **Step 2 (ID Filtering):** Identify `is_functional = (frame->id == UDS_CAN_ID_FUNC_REQ)`. Ignore unknown IDs and `dlc == 0`.
3. **Step 3 (RX Handling):**
   - **SF:** Validate `sf_len >= 1 && sf_len <= 7 && (sf_len + 1U) <= frame->dlc`. Pass to `s_tp.rx_cb()`.
   - **FF:** Physical only (`!is_functional`), `dlc == 8`, `ff_len >= 8`. If `ff_len > ISOTP_RX_BUF_SIZE`, transmit `FC(OVERFLOW)` and remain `IDLE`. Otherwise copy 6 bytes, set `rx_next_sn = 1`, `rx_cr_timer_ms = ISOTP_N_CR_TIMEOUT_MS`, transmit `FC(CTS, ISOTP_BLOCK_SIZE, ISOTP_STMIN_MS)`, enter `RX_CF`.
   - **CF:** Physical only & `state == RX_CF`. Verify `(data[0] & 0x0FU) == rx_next_sn` (else abort to `IDLE`). Copy `min(7, remaining)`, increment `rx_next_sn = (rx_next_sn + 1U) & 0x0FU`, reload `rx_cr_timer_ms`. When complete, go `IDLE` and call `rx_cb()`. If `ISOTP_BLOCK_SIZE > 0` and block finished, send another `FC(CTS)`.
   - **FC:** Physical only & `state == TX_WAIT_FC`. `CTS`: decode `STmin` (`0x00..0x7F` = ms, `0xF1..0xF9` = 100..900 us -> treat as 1 ms, reserved values -> `127 ms`), store `BS`, enter `TX_CF`. `WAIT`: reload `tx_bs_timer_ms`. `OVERFLOW`: abort to `IDLE`.
4. **Step 4 (`iso_tp_send`):** Build padded 8-byte SF if `len <= 7`, else copy into `tx_buf`, send FF, start `N_Bs` timer, enter `TX_WAIT_FC`.
5. **Step 5 (`iso_tp_tick_1ms`):** Enforce `N_Cr` in `RX_CF`, `N_Bs` in `TX_WAIT_FC`, and `STmin` + `BS` pacing in `TX_CF`.

## 5. Common Pitfalls & Edge Cases (ISO 15765-2 / DiVa Classics!)
- **Always pad TX frames to 8 bytes** (`dlc = 8`, unused bytes = `ISOTP_TX_PAD_BYTE`) — automotive testers reject short DLCs!
- **Functional addressing is SF-only:** Ignore FF, CF, and FC arriving on `UDS_CAN_ID_FUNC_REQ`.
- **Functional TesterPresent (`0x3E 0x80`) during multi-frame RX/TX:** Do NOT abort an ongoing physical multi-frame transfer when a functional `0x3E 0x80` arrives!
- **Unexpected SF/FF during `RX_CF`:** ISO 15765-2 requires aborting the stale RX and immediately starting the new physical SF/FF.
- **Bad `SN` in CF:** Must abort reception immediately without sending an FC or UDS response.
- **Reserved `STmin` values (`0x80..0xF0`, `0xFA..0xFF`):** ISO 15765-2 mandates using max `127 ms` (`0x7F`).

## 6. How to Test
```bash
mingw32-make BOARD=host_sim test
```
See `tests/test_iso_tp.c` for SF, multi-frame RX/TX, wrong SN abort, `N_Cr`/`N_Bs` timeouts, and buffer overflow FC tests.
