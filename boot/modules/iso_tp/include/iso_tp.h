/**
 * @file iso_tp.h
 * @brief ISO 15765-2 (ISO-TP) CAN Transport Layer — segmentation, reassembly, Flow Control & timers.
 */
#ifndef BOOT_ISO_TP_H
#define BOOT_ISO_TP_H

#include "os_can.h"
#include "platform_types.h"
#include "uds_cfg.h"

/** ISO 15765-2 Network Protocol Control Information (N_PCI) frame types (upper nibble of byte 0). */
typedef enum {
    ISOTP_PCI_SF = 0x00U, /**< Single Frame */
    ISOTP_PCI_FF = 0x10U, /**< First Frame */
    ISOTP_PCI_CF = 0x20U, /**< Consecutive Frame */
    ISOTP_PCI_FC = 0x30U  /**< Flow Control */
} isotp_pci_t;

/** Flow Control FlowStatus values (lower nibble of byte 0 in FC frame). */
typedef enum {
    ISOTP_FC_CTS      = 0x00U, /**< Continue To Send */
    ISOTP_FC_WAIT     = 0x01U, /**< Wait */
    ISOTP_FC_OVERFLOW = 0x02U  /**< Buffer Overflow */
} isotp_fc_status_t;

/** Callback delivered to UDS Server when a complete message has been reassembled. */
typedef void (*isotp_rx_indication_cb_t)(const uint8_t *data, uint16_t len, bool is_functional);

/** Initialize ISO-TP state machine and register CAN RX callback with os/. */
rc_t iso_tp_init(os_can_bus_t bus, isotp_rx_indication_cb_t on_rx_complete);

/** Feed an incoming CAN frame into ISO-TP (also wired automatically to os_can_register_rx_cb). */
void iso_tp_on_can_rx(os_can_bus_t bus, const os_can_frame_t *frame);

/** Begin transmitting a UDS response payload (1..ISOTP_TX_BUF_SIZE bytes) over physical response CAN ID. */
rc_t iso_tp_send(const uint8_t *data, uint16_t len);

/** 1 ms periodic tick: advances N_Bs / N_Cr timeouts and STmin consecutive-frame pacing. */
void iso_tp_tick_1ms(void);

/** Returns true if ISO-TP is currently busy transmitting a multi-frame response. */
bool iso_tp_is_tx_busy(void);

#endif /* BOOT_ISO_TP_H */
