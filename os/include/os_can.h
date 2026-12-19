/**
 * @file os_can.h
 * @brief Hardware-independent CAN bus interface exposed by os/ to boot/ and app/.
 */
#ifndef OS_CAN_H
#define OS_CAN_H

#include "platform_types.h"

#define OS_CAN_MAX_DLC (8U)

typedef enum {
    OS_CAN_BUS_0 = 0U,
    OS_CAN_BUS_COUNT
} os_can_bus_t;

typedef struct {
    uint32_t id;
    uint8_t  dlc;
    bool     is_extended;
    uint8_t  data[OS_CAN_MAX_DLC];
} os_can_frame_t;

/** Callback invoked by os/ when a CAN frame arrives (called from cooperative poll context). */
typedef void (*os_can_rx_cb_t)(os_can_bus_t bus, const os_can_frame_t *frame);

/** Register receive callback for a CAN bus. */
rc_t os_can_register_rx_cb(os_can_bus_t bus, os_can_rx_cb_t cb);

/** Queue/transmit a classic 8-byte CAN frame. */
rc_t os_can_transmit(os_can_bus_t bus, const os_can_frame_t *frame);

#endif /* OS_CAN_H */
