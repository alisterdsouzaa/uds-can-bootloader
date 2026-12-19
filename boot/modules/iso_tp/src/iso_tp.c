/**
 * @file iso_tp.c
 * @brief ISO 15765-2 (ISO-TP) skeleton — follow boot/modules/iso_tp/GUIDE.md step by step.
 */
#include "iso_tp.h"

#include <string.h>

typedef enum {
    ISOTP_STATE_IDLE = 0,
    ISOTP_STATE_RX_CF,
    ISOTP_STATE_TX_WAIT_FC,
    ISOTP_STATE_TX_CF
} isotp_state_t;

typedef struct {
    os_can_bus_t             bus;
    isotp_rx_indication_cb_t rx_cb;
    isotp_state_t            state;

    /* RX reassembly state */
    uint8_t  rx_buf[ISOTP_RX_BUF_SIZE];
    uint16_t rx_expected_len;
    uint16_t rx_received_len;
    uint8_t  rx_next_sn;
    uint8_t  rx_block_cnt;
    uint16_t rx_cr_timer_ms;

    /* TX segmentation state */
    uint8_t  tx_buf[ISOTP_TX_BUF_SIZE];
    uint16_t tx_total_len;
    uint16_t tx_sent_len;
    uint8_t  tx_next_sn;
    uint8_t  tx_peer_bs;
    uint8_t  tx_peer_stmin_ms;
    uint8_t  tx_block_cnt;
    uint16_t tx_bs_timer_ms;
    uint16_t tx_stmin_timer_ms;
} isotp_ctx_t;

static isotp_ctx_t s_tp;

rc_t iso_tp_init(os_can_bus_t bus, isotp_rx_indication_cb_t on_rx_complete)
{
    memset(&s_tp, 0, sizeof(s_tp));
    s_tp.bus   = bus;
    s_tp.rx_cb = on_rx_complete;
    s_tp.state = ISOTP_STATE_IDLE;

    /* TODO(step 1): Register iso_tp_on_can_rx with os_can_register_rx_cb(bus, iso_tp_on_can_rx). */
    return RC_OK;
}

void iso_tp_on_can_rx(os_can_bus_t bus, const os_can_frame_t *frame)
{
    /* TODO(step 2): Filter frame->id against UDS_CAN_ID_PHYS_REQ (physical) and UDS_CAN_ID_FUNC_REQ (functional).
     * Ignore all other CAN IDs and frames with dlc == 0. */
    /* TODO(step 3): Decode PCI = frame->data[0] & 0xF0U:
     *   - ISOTP_PCI_SF (0x00): Validate sf_len in [1..7] and (sf_len + 1 <= frame->dlc).
     *       * Functional TesterPresent (0x3E 0x80) may arrive mid-transfer — pass through without aborting TX/RX!
     *       * Copy payload and invoke s_tp.rx_cb(payload, sf_len, is_functional).
     *   - ISOTP_PCI_FF (0x10): Physical only! Ignore if functional or frame->dlc < 8.
     *       * Decode 12-bit length = ((data[0] & 0x0F) << 8) | data[1]; reject if len <= 7.
     *       * If len > ISOTP_RX_BUF_SIZE, send FC(OVERFLOW) and stay IDLE.
     *       * Copy first 6 bytes, set rx_next_sn = 1, send FC(CTS, ISOTP_BLOCK_SIZE, ISOTP_STMIN_MS), enter RX_CF.
     *   - ISOTP_PCI_CF (0x20): Physical only & state == RX_CF.
     *       * Check sequence number (data[0] & 0x0F) == rx_next_sn; abort to IDLE on mismatch!
     *       * Copy up to 7 remaining bytes, wrap rx_next_sn = (rx_next_sn + 1) & 0x0F, reset rx_cr_timer_ms.
     *       * When rx_received_len == rx_expected_len -> IDLE & invoke rx_cb.
     *       * Else if BS reached -> send next FC(CTS).
     *   - ISOTP_PCI_FC (0x30): Physical only & state == TX_WAIT_FC.
     *       * Handle CTS (save peer BS & STmin, enter TX_CF), WAIT (reset N_Bs timer), OVERFLOW (abort TX -> IDLE). */
    UNUSED(bus);
    UNUSED(frame);
}

rc_t iso_tp_send(const uint8_t *data, uint16_t len)
{
    /* TODO(step 4): Reject NULL, len == 0, len > ISOTP_TX_BUF_SIZE, or busy TX.
     *   - If len <= 7: build padded 8-byte Single Frame (data[0] = len, payload, pad with ISOTP_TX_PAD_BYTE)
     *     and call os_can_transmit(s_tp.bus, &frame).
     *   - If len > 7: copy to s_tp.tx_buf, send First Frame (0x10 | (len >> 8), len & 0xFF, first 6 bytes),
     *     set tx_next_sn = 1, tx_bs_timer_ms = ISOTP_N_BS_TIMEOUT_MS, state = ISOTP_STATE_TX_WAIT_FC. */
    UNUSED(data);
    UNUSED(len);
    return RC_ERR_UNSUPPORTED;
}

void iso_tp_tick_1ms(void)
{
    /* TODO(step 5):
     *   - In RX_CF: decrement rx_cr_timer_ms; if 0 -> abort RX back to IDLE (N_Cr timeout).
     *   - In TX_WAIT_FC: decrement tx_bs_timer_ms; if 0 -> abort TX back to IDLE (N_Bs timeout).
     *   - In TX_CF: pace by tx_stmin_timer_ms; send next padded CF with tx_next_sn (wrapping 0..15).
     *     When all bytes sent -> IDLE; else if peer BS > 0 and block count hit -> TX_WAIT_FC with N_Bs timer. */
}

bool iso_tp_is_tx_busy(void)
{
    return (s_tp.state == ISOTP_STATE_TX_WAIT_FC) || (s_tp.state == ISOTP_STATE_TX_CF);
}
