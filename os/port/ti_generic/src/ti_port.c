/**
 * @file ti_port.c
 * @brief TI ARM Cortex-M Eval Board OS/HAL port template (see GUIDE.md to adapt to your exact TI MCU).
 */
#include "board_cfg.h"
#include "img_header.h"
#include "os_api.h"

#include <string.h>

/* Standard ARM Cortex-M System Control Space registers */
#define CM_SYST_CSR   (*(volatile uint32_t *)0xE000E010UL)
#define CM_SYST_RVR   (*(volatile uint32_t *)0xE000E014UL)
#define CM_SYST_CVR   (*(volatile uint32_t *)0xE000E018UL)
#define CM_NVIC_ICER0 (*(volatile uint32_t *)0xE000E180UL)
#define CM_NVIC_ICPR0 (*(volatile uint32_t *)0xE000E280UL)
#define CM_SCB_ICSR   (*(volatile uint32_t *)0xE000ED04UL)
#define CM_SCB_VTOR   (*(volatile uint32_t *)0xE000ED08UL)
#define CM_SCB_AIRCR  (*(volatile uint32_t *)0xE000ED0CUL)

#define CM_ICSR_PENDSTCLR (1UL << 25U)
#define CM_ICSR_PENDSVCLR (1UL << 27U)
#define CM_AIRCR_SYSRESET (0x05FA0004UL)

__attribute__((section(".handover"), used))
static uint8_t s_handover_ram[BOARD_HANDOVER_SIZE];

static uint8_t           s_nvm_ram[BOARD_NVM_SIZE];
static volatile uint32_t s_tick_ms = 0U;
static os_can_rx_cb_t    s_can_cb  = NULL;

void SysTick_Handler(void);
void SysTick_Handler(void)
{
    s_tick_ms++;
}

void os_port_init(void)
{
    /* TODO(step 1): Configure TI system clock (SYSCTL on TM4C or SYSCTL/CKM on MSPM0). */
    /* TODO(step 2): Configure SysTick for 1 ms interrupt. */
    /* TODO(step 3): Configure GPIO status LED and CAN peripheral (DCAN on TM4C, MCAN on MSPM0/AM263). */
    memset(s_nvm_ram, 0xFF, sizeof(s_nvm_ram));
}

void os_port_poll(void)
{
    /* TODO(step 4): Poll TI CAN RX FIFO / message objects and call s_can_cb(OS_CAN_BUS_0, &frame). */
    (void)s_can_cb;
}

uint32_t os_sys_get_tick_ms(void)
{
    return s_tick_ms;
}

void os_sys_reset(void)
{
    __asm volatile ("dsb");
    CM_SCB_AIRCR = CM_AIRCR_SYSRESET;
    __asm volatile ("dsb");
    for (;;) {
        /* Wait for reset */
    }
}

bool os_sys_validate_app_entry(uint32_t start_addr, uint32_t image_len)
{
    if ((start_addr < BOARD_APP_START_ADDR) || (image_len < 8U)) {
        return false;
    }
    const volatile uint32_t *vec = (const volatile uint32_t *)start_addr;
    uint32_t initial_msp = vec[0];
    uint32_t reset_entry = vec[1];
    uint32_t ram_end     = BOARD_RAM_START_ADDR + BOARD_RAM_SIZE;

    bool msp_ok   = (initial_msp > BOARD_RAM_START_ADDR) && (initial_msp <= ram_end);
    bool reset_ok = ((reset_entry & 1UL) == 1UL) &&
                    (reset_entry > start_addr) &&
                    ((reset_entry - start_addr) < image_len);
    return msp_ok && reset_ok;
}

void os_sys_jump_to_app(uint32_t start_addr)
{
    const volatile uint32_t *vec = (const volatile uint32_t *)start_addr;
    uint32_t app_msp   = vec[0];
    uint32_t app_reset = vec[1];

    __asm volatile ("cpsid i" : : : "memory");
    CM_SYST_CSR = 0U;
    CM_SYST_RVR = 0U;
    CM_SYST_CVR = 0U;

    /* Note: expand loop if your TI MCU has > 32 NVIC IRQs */
    CM_NVIC_ICER0 = 0xFFFFFFFFUL;
    CM_NVIC_ICPR0 = 0xFFFFFFFFUL;
    CM_SCB_ICSR   = CM_ICSR_PENDSTCLR | CM_ICSR_PENDSVCLR;
    CM_SCB_VTOR   = start_addr;

    __asm volatile ("dsb");
    __asm volatile ("isb");

    __asm volatile ("msr msp, %0" : : "r"(app_msp) : "memory");
    __asm volatile ("cpsie i" : : : "memory");

    void (*entry)(void) = (void (*)(void))app_reset;
    entry();

    for (;;) {
        /* Never returns */
    }
}

void os_sys_watchdog_kick(void)
{
    /* TODO(step 7): Kick TI Watchdog peripheral if enabled. */
}

void os_led_set(uint8_t led_idx, bool on)
{
    /* TODO(step 3): Drive LaunchPad LED GPIO. */
    UNUSED(led_idx);
    UNUSED(on);
}

rc_t os_can_register_rx_cb(os_can_bus_t bus, os_can_rx_cb_t cb)
{
    if (bus != OS_CAN_BUS_0) {
        return RC_ERR_RANGE;
    }
    s_can_cb = cb;
    return RC_OK;
}

rc_t os_can_transmit(os_can_bus_t bus, const os_can_frame_t *frame)
{
    if ((bus != OS_CAN_BUS_0) || (frame == NULL)) {
        return RC_ERR_RANGE;
    }
    /* TODO(step 4): Transmit frame via TI CAN peripheral (MCAN TX FIFO / DCAN Message Object). */
    return RC_ERR_UNSUPPORTED;
}

rc_t os_storage_get_info(os_storage_dev_t dev, os_storage_info_t *info)
{
    if (info == NULL) {
        return RC_ERR_NULL;
    }
    switch (dev) {
        case OS_SD_FLASH_APP:
            info->base_addr         = BOARD_APP_START_ADDR;
            info->size              = BOARD_APP_PARTITION_SIZE;
            info->write_align_bytes = BOARD_FLASH_WRITE_ALIGN;
            info->erased_byte       = 0xFFU;
            return RC_OK;

        case OS_SD_BOOT_HEADER:
            info->base_addr         = BOARD_BOOT_HEADER_ADDR;
            info->size              = IMG_HEADER_SIZE;
            info->write_align_bytes = BOARD_FLASH_WRITE_ALIGN;
            info->erased_byte       = 0xFFU;
            return RC_OK;

        case OS_SD_APP_HEADER:
            info->base_addr         = BOARD_APP_HEADER_ADDR;
            info->size              = IMG_HEADER_SIZE;
            info->write_align_bytes = BOARD_FLASH_WRITE_ALIGN;
            info->erased_byte       = 0xFFU;
            return RC_OK;

        case OS_SD_NVM:
            info->base_addr         = 0U;
            info->size              = BOARD_NVM_SIZE;
            info->write_align_bytes = 1U;
            info->erased_byte       = 0xFFU;
            return RC_OK;

        case OS_SD_HANDOVER:
            info->base_addr         = BOARD_HANDOVER_ADDR;
            info->size              = BOARD_HANDOVER_SIZE;
            info->write_align_bytes = 1U;
            info->erased_byte       = 0x00U;
            return RC_OK;

        default:
            return RC_ERR_RANGE;
    }
}

rc_t os_storage_read(os_storage_dev_t dev, uint8_t *dst, uint32_t offset, uint32_t len)
{
    os_storage_info_t info;
    rc_t rc = os_storage_get_info(dev, &info);
    if (rc != RC_OK) {
        return rc;
    }
    if (dst == NULL) {
        return RC_ERR_NULL;
    }
    if ((offset > info.size) || (len > (info.size - offset))) {
        return RC_ERR_RANGE;
    }

    if (dev == OS_SD_HANDOVER) {
        memcpy(dst, &s_handover_ram[offset], len);
        return RC_OK;
    }
    if (dev == OS_SD_NVM) {
        memcpy(dst, &s_nvm_ram[offset], len);
        return RC_OK;
    }

    const uint8_t *flash_ptr = (const uint8_t *)(uintptr_t)(info.base_addr + offset);
    memcpy(dst, flash_ptr, len);
    return RC_OK;
}

rc_t os_storage_write(os_storage_dev_t dev, uint32_t offset, const uint8_t *src, uint32_t len)
{
    os_storage_info_t info;
    rc_t rc = os_storage_get_info(dev, &info);
    if (rc != RC_OK) {
        return rc;
    }
    if (src == NULL) {
        return RC_ERR_NULL;
    }
    if ((offset > info.size) || (len > (info.size - offset))) {
        return RC_ERR_RANGE;
    }

    if (dev == OS_SD_HANDOVER) {
        memcpy(&s_handover_ram[offset], src, len);
        return RC_OK;
    }
    if (dev == OS_SD_NVM) {
        memcpy(&s_nvm_ram[offset], src, len);
        return RC_OK;
    }
    if (dev == OS_SD_FLASH_APP || dev == OS_SD_APP_HEADER) {
        /* TODO(step 5): Program TI internal Flash respecting BOARD_FLASH_WRITE_ALIGN (4B on TM4C, 8B+ECC on MSPM0). */
        return RC_ERR_UNSUPPORTED;
    }
    return RC_ERR_UNSUPPORTED;
}

rc_t os_storage_erase(os_storage_dev_t dev, uint32_t offset, uint32_t len)
{
    os_storage_info_t info;
    rc_t rc = os_storage_get_info(dev, &info);
    if (rc != RC_OK) {
        return rc;
    }
    if ((offset > info.size) || (len > (info.size - offset))) {
        return RC_ERR_RANGE;
    }

    if (dev == OS_SD_HANDOVER) {
        memset(&s_handover_ram[offset], 0, len);
        return RC_OK;
    }
    if (dev == OS_SD_NVM) {
        memset(&s_nvm_ram[offset], 0xFF, len);
        return RC_OK;
    }
    if (dev == OS_SD_FLASH_APP) {
        /* TODO(step 5): Erase all TI Flash sectors/pages overlapping [BOARD_APP_START_ADDR + offset, +len).
         * Never allow erasing the Bootloader partition (< BOARD_APP_START_ADDR)! */
        return RC_ERR_UNSUPPORTED;
    }
    return RC_ERR_UNSUPPORTED;
}
