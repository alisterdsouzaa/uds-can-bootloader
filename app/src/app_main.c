/**
 * @file app_main.c
 * @brief Minimal plug-and-play Demo Application demonstrating how ANY app pairs with open-uds-boot.
 *
 * Notice how clean this is:
 *   1. ZERO MCU/register includes — compiles identically for STM32F446RE, TI LaunchPad, and host_sim!
 *   2. Reserves `.app_header` (NOLOAD) via linker script; signed post-build by tools/img_sign.py.
 *   3. Listens for UDS Programming Session request (0x10 02), replies 0x7F 10 78, writes
 *      HANDOVER_CMD_ENTER_PROG_SESSION to OS_SD_HANDOVER, and resets into the Bootloader.
 */
#include "app_config.h"
#include "handover.h"
#include "img_header.h"
#include "os_api.h"

#include <string.h>

static uint32_t s_hb_timer_ms      = 0U;
static bool     s_led_state        = false;
static bool     s_reset_pending    = false;
static uint16_t s_reset_delay_ms   = 0U;
static uint8_t  s_app_major        = 0U;
static uint8_t  s_app_minor        = 0U;

static void app_on_can_rx(os_can_bus_t bus, const os_can_frame_t *frame)
{
    if ((bus != OS_CAN_BUS_0) || (frame == NULL) || (frame->id != APP_CAN_ID_PHYS_REQ) || (frame->dlc < 3U)) {
        return;
    }

    /* Detect ISO-TP Single Frame carrying UDS 0x10 0x02 (Programming Session request) */
    if ((frame->data[0] == 0x02U) && (frame->data[1] == 0x10U) && ((frame->data[2] & 0x7FU) == 0x02U)) {
        /* 1. Send NRC 0x78 (ResponsePending) unless suppress bit set */
        if ((frame->data[2] & 0x80U) == 0U) {
            os_can_frame_t resp;
            resp.id          = APP_CAN_ID_PHYS_RESP;
            resp.dlc         = 8U;
            resp.is_extended = false;
            resp.data[0]     = 0x03U;
            resp.data[1]     = 0x7FU;
            resp.data[2]     = 0x10U;
            resp.data[3]     = 0x78U;
            memset(&resp.data[4], 0xAA, 4U);
            (void)os_can_transmit(OS_CAN_BUS_0, &resp);
        }

        /* 2. Seal handover mailbox so Bootloader boots straight into Programming Session */
        handover_record_t rec;
        handover_clear(&rec);
        rec.cmd = (uint8_t)HANDOVER_CMD_ENTER_PROG_SESSION;
        handover_seal(&rec);
        (void)os_storage_write(OS_SD_HANDOVER, 0U, (const uint8_t *)&rec, (uint32_t)sizeof(rec));

        /* 3. Trigger delayed software reset so NRC 0x78 exits CAN TX mailbox first */
        s_reset_pending  = true;
        s_reset_delay_ms = APP_RESET_DELAY_MS;
    }
}

void os_app_init(void)
{
    uint8_t raw_hdr[IMG_HEADER_SIZE];
    img_header_t hdr;

    s_hb_timer_ms   = 0U;
    s_led_state     = false;
    s_reset_pending = false;

    /* Read our own post-build signed header cleanly via os_storage_read() */
    if ((os_storage_read(OS_SD_APP_HEADER, raw_hdr, 0U, IMG_HEADER_SIZE) == RC_OK) &&
        img_header_validate_raw(raw_hdr, &hdr)) {
        s_app_major = (uint8_t)(hdr.version.major & 0xFFU);
        s_app_minor = (uint8_t)(hdr.version.minor & 0xFFU);
    }

    (void)os_can_register_rx_cb(OS_CAN_BUS_0, app_on_can_rx);
}

void os_app_runnable_1ms(void)
{
    if (s_reset_pending) {
        if (s_reset_delay_ms > 0U) {
            s_reset_delay_ms--;
        } else {
            os_sys_reset();
        }
        return;
    }

    s_hb_timer_ms++;
    if (s_hb_timer_ms >= APP_HEARTBEAT_MS) {
        s_hb_timer_ms = 0U;
        s_led_state   = !s_led_state;
        os_led_set(0U, s_led_state);

        /* Broadcast a simple heartbeat CAN frame carrying our signed app version */
        os_can_frame_t hb;
        hb.id          = APP_CAN_ID_HEARTBEAT;
        hb.dlc         = 4U;
        hb.is_extended = false;
        hb.data[0]     = 0xAAU;
        hb.data[1]     = s_app_major;
        hb.data[2]     = s_app_minor;
        hb.data[3]     = s_led_state ? 1U : 0U;
        memset(&hb.data[4], 0, 4U);
        (void)os_can_transmit(OS_CAN_BUS_0, &hb);
    }
}

void os_app_runnable_idle(void)
{
    /* Put your own application background logic here! */
}
