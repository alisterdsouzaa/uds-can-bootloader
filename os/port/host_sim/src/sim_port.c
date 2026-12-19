/**
 * @file sim_port.c
 * @brief Fully working PC Host Simulator implementation of os_api.h / os_can.h / os_storage.h.
 */
#include "board_cfg.h"
#include "host_sim.h"
#include "img_header.h"

#include <string.h>

#define SIM_CAN_QUEUE_CAP (64U)

typedef struct {
    os_can_frame_t frames[SIM_CAN_QUEUE_CAP];
    uint32_t       head;
    uint32_t       tail;
    uint32_t       count;
} sim_can_queue_t;

static uint32_t        s_tick_ms = 0U;
static bool            s_reset_requested = false;
static uint32_t        s_jumped_app_addr = 0U;
static bool            s_leds[4] = { false, false, false, false };
static os_can_rx_cb_t  s_rx_cb[OS_CAN_BUS_COUNT] = { NULL };
static sim_can_queue_t s_rx_q[OS_CAN_BUS_COUNT];
static sim_can_queue_t s_tx_q[OS_CAN_BUS_COUNT];

static uint8_t s_boot_header[IMG_HEADER_SIZE];
static uint8_t s_app_flash[BOARD_APP_PARTITION_SIZE];
static uint8_t s_nvm[BOARD_NVM_SIZE];
static uint8_t s_handover[BOARD_HANDOVER_SIZE];
static bool    s_initialized = false;

static rc_t queue_push(sim_can_queue_t *q, const os_can_frame_t *f)
{
    if (q->count >= SIM_CAN_QUEUE_CAP) {
        return RC_ERR_BUSY;
    }
    q->frames[q->head] = *f;
    q->head = (q->head + 1U) % SIM_CAN_QUEUE_CAP;
    q->count++;
    return RC_OK;
}

static bool queue_pop(sim_can_queue_t *q, os_can_frame_t *out)
{
    if (q->count == 0U) {
        return false;
    }
    *out = q->frames[q->tail];
    q->tail = (q->tail + 1U) % SIM_CAN_QUEUE_CAP;
    q->count--;
    return true;
}

/* ── Simulator Control API ───────────────────────────────────────────────── */

void host_sim_reset_all(void)
{
    s_tick_ms         = 0U;
    s_reset_requested = false;
    s_jumped_app_addr = 0U;
    memset(s_leds, 0, sizeof(s_leds));
    memset(s_rx_cb, 0, sizeof(s_rx_cb));
    memset(s_rx_q, 0, sizeof(s_rx_q));
    memset(s_tx_q, 0, sizeof(s_tx_q));

    memset(s_boot_header, 0xFF, sizeof(s_boot_header));
    memset(s_app_flash, 0xFF, sizeof(s_app_flash));
    memset(s_nvm, 0xFF, sizeof(s_nvm));
    memset(s_handover, 0x00, sizeof(s_handover));
    s_initialized = true;
}

void host_sim_soft_reset(void)
{
    s_tick_ms         = 0U;
    s_reset_requested = false;
    s_jumped_app_addr = 0U;
    memset(s_rx_q, 0, sizeof(s_rx_q));
    memset(s_tx_q, 0, sizeof(s_tx_q));
    /* Flash, NVM, and Handover RAM intentionally survive software reset! */
}

void host_sim_advance_ms(uint32_t delta_ms)
{
    s_tick_ms += delta_ms;
}

rc_t host_sim_inject_can_rx(os_can_bus_t bus, const os_can_frame_t *frame)
{
    if ((bus >= OS_CAN_BUS_COUNT) || (frame == NULL)) {
        return RC_ERR_RANGE;
    }
    return queue_push(&s_rx_q[bus], frame);
}

bool host_sim_pop_can_tx(os_can_bus_t bus, os_can_frame_t *out_frame)
{
    if ((bus >= OS_CAN_BUS_COUNT) || (out_frame == NULL)) {
        return false;
    }
    return queue_pop(&s_tx_q[bus], out_frame);
}

uint32_t host_sim_tx_count(os_can_bus_t bus)
{
    if (bus >= OS_CAN_BUS_COUNT) {
        return 0U;
    }
    return s_tx_q[bus].count;
}

void host_sim_load_boot_header(const uint8_t raw_header[128])
{
    if (raw_header != NULL) {
        memcpy(s_boot_header, raw_header, IMG_HEADER_SIZE);
    }
}

rc_t host_sim_load_app_flash(uint32_t offset, const uint8_t *data, uint32_t len)
{
    if (data == NULL) {
        return RC_ERR_NULL;
    }
    if ((offset > BOARD_APP_PARTITION_SIZE) || (len > (BOARD_APP_PARTITION_SIZE - offset))) {
        return RC_ERR_RANGE;
    }
    memcpy(&s_app_flash[offset], data, len);
    return RC_OK;
}

bool host_sim_was_reset_requested(void)
{
    return s_reset_requested;
}

uint32_t host_sim_get_jumped_app_addr(void)
{
    return s_jumped_app_addr;
}

void host_sim_clear_events(void)
{
    s_reset_requested = false;
    s_jumped_app_addr = 0U;
}

const uint8_t *host_sim_get_app_flash_buf(void)
{
    return s_app_flash;
}

const uint8_t *host_sim_get_nvm_buf(void)
{
    return s_nvm;
}

/* ── OS Port Implementation ──────────────────────────────────────────────── */

void os_port_init(void)
{
    if (!s_initialized) {
        host_sim_reset_all();
    }
}

void os_port_poll(void)
{
    for (uint32_t b = 0U; b < (uint32_t)OS_CAN_BUS_COUNT; ++b) {
        os_can_frame_t frame;
        while (queue_pop(&s_rx_q[b], &frame)) {
            if (s_rx_cb[b] != NULL) {
                s_rx_cb[b]((os_can_bus_t)b, &frame);
            }
        }
    }
}

uint32_t os_sys_get_tick_ms(void)
{
    return s_tick_ms;
}

void os_sys_reset(void)
{
    s_reset_requested = true;
}

bool os_sys_validate_app_entry(uint32_t start_addr, uint32_t image_len)
{
    /* Verify simulated Cortex-M vector table at start of virtual App Flash. */
    if ((start_addr != BOARD_APP_START_ADDR) || (image_len < 8U) || (image_len > BOARD_APP_PARTITION_SIZE)) {
        return false;
    }
    uint32_t initial_msp = le32_read(&s_app_flash[0]);
    uint32_t reset_entry = le32_read(&s_app_flash[4]);
    uint32_t ram_end     = BOARD_RAM_START_ADDR + BOARD_RAM_SIZE;

    bool msp_ok   = (initial_msp > BOARD_RAM_START_ADDR) && (initial_msp <= ram_end);
    bool reset_ok = ((reset_entry & 1UL) == 1UL) &&
                    (reset_entry > start_addr) &&
                    ((reset_entry - start_addr) < image_len);
    return msp_ok && reset_ok;
}

void os_sys_jump_to_app(uint32_t start_addr)
{
    s_jumped_app_addr = start_addr;
}

void os_sys_watchdog_kick(void)
{
    /* No-op in simulator */
}

void os_led_set(uint8_t led_idx, bool on)
{
    if (led_idx < 4U) {
        s_leds[led_idx] = on;
    }
}

rc_t os_can_register_rx_cb(os_can_bus_t bus, os_can_rx_cb_t cb)
{
    if (bus >= OS_CAN_BUS_COUNT) {
        return RC_ERR_RANGE;
    }
    s_rx_cb[bus] = cb;
    return RC_OK;
}

rc_t os_can_transmit(os_can_bus_t bus, const os_can_frame_t *frame)
{
    if ((bus >= OS_CAN_BUS_COUNT) || (frame == NULL)) {
        return RC_ERR_RANGE;
    }
    if (frame->dlc > OS_CAN_MAX_DLC) {
        return RC_ERR_RANGE;
    }
    return queue_push(&s_tx_q[bus], frame);
}

static uint8_t *get_storage_backing(os_storage_dev_t dev, os_storage_info_t *info)
{
    switch (dev) {
        case OS_SD_FLASH_APP:
            info->base_addr         = BOARD_APP_START_ADDR;
            info->size              = BOARD_APP_PARTITION_SIZE;
            info->write_align_bytes = BOARD_FLASH_WRITE_ALIGN;
            info->erased_byte       = 0xFFU;
            return s_app_flash;

        case OS_SD_BOOT_HEADER:
            info->base_addr         = BOARD_BOOT_HEADER_ADDR;
            info->size              = IMG_HEADER_SIZE;
            info->write_align_bytes = BOARD_FLASH_WRITE_ALIGN;
            info->erased_byte       = 0xFFU;
            return s_boot_header;

        case OS_SD_APP_HEADER:
            info->base_addr         = BOARD_APP_HEADER_ADDR;
            info->size              = IMG_HEADER_SIZE;
            info->write_align_bytes = BOARD_FLASH_WRITE_ALIGN;
            info->erased_byte       = 0xFFU;
            return &s_app_flash[BOARD_APP_PARTITION_SIZE - IMG_HEADER_SIZE];

        case OS_SD_NVM:
            info->base_addr         = 0U;
            info->size              = BOARD_NVM_SIZE;
            info->write_align_bytes = 1U;
            info->erased_byte       = 0xFFU;
            return s_nvm;

        case OS_SD_HANDOVER:
            info->base_addr         = 0U;
            info->size              = BOARD_HANDOVER_SIZE;
            info->write_align_bytes = 1U;
            info->erased_byte       = 0x00U;
            return s_handover;

        default:
            return NULL;
    }
}

rc_t os_storage_get_info(os_storage_dev_t dev, os_storage_info_t *info)
{
    if (info == NULL) {
        return RC_ERR_NULL;
    }
    if (get_storage_backing(dev, info) == NULL) {
        return RC_ERR_RANGE;
    }
    return RC_OK;
}

rc_t os_storage_read(os_storage_dev_t dev, uint8_t *dst, uint32_t offset, uint32_t len)
{
    os_storage_info_t info;
    uint8_t *buf = get_storage_backing(dev, &info);
    if (buf == NULL) {
        return RC_ERR_RANGE;
    }
    if (dst == NULL) {
        return RC_ERR_NULL;
    }
    if ((offset > info.size) || (len > (info.size - offset))) {
        return RC_ERR_RANGE;
    }
    if (len > 0U) {
        memcpy(dst, &buf[offset], len);
    }
    return RC_OK;
}

rc_t os_storage_write(os_storage_dev_t dev, uint32_t offset, const uint8_t *src, uint32_t len)
{
    os_storage_info_t info;
    uint8_t *buf = get_storage_backing(dev, &info);
    if (buf == NULL) {
        return RC_ERR_RANGE;
    }
    if (dev == OS_SD_BOOT_HEADER) {
        return RC_ERR_UNSUPPORTED; /* Bootloader header is read-only */
    }
    if (src == NULL) {
        return RC_ERR_NULL;
    }
    if ((offset > info.size) || (len > (info.size - offset))) {
        return RC_ERR_RANGE;
    }
    if ((info.write_align_bytes > 1U) &&
        (((offset % info.write_align_bytes) != 0U) || ((len % info.write_align_bytes) != 0U))) {
        return RC_ERR_ALIGN;
    }
    if (dev == OS_SD_FLASH_APP || dev == OS_SD_APP_HEADER) {
        /* Realistic NOR Flash physics: programming can only clear bits (1 -> 0). */
        for (uint32_t i = 0U; i < len; ++i) {
            buf[offset + i] &= src[i];
        }
    } else if (len > 0U) {
        memcpy(&buf[offset], src, len);
    }
    return RC_OK;
}

rc_t os_storage_erase(os_storage_dev_t dev, uint32_t offset, uint32_t len)
{
    os_storage_info_t info;
    uint8_t *buf = get_storage_backing(dev, &info);
    if (buf == NULL) {
        return RC_ERR_RANGE;
    }
    if (dev == OS_SD_BOOT_HEADER) {
        return RC_ERR_UNSUPPORTED;
    }
    if ((offset > info.size) || (len > (info.size - offset))) {
        return RC_ERR_RANGE;
    }
    if (len > 0U) {
        memset(&buf[offset], info.erased_byte, len);
    }
    return RC_OK;
}
