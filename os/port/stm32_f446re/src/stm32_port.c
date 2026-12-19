/**
 * @file stm32_port.c
 * @brief STM32 Nucleo-F446RE OS/HAL port skeleton (follow GUIDE.md step by step to bring up HW).
 */
#include "board_cfg.h"
#include "img_header.h"
#include "os_api.h"

#include <string.h>

/* Cortex-M4 System Control Space registers */
#define CM4_SYST_CSR   (*(volatile uint32_t *)0xE000E010UL)
#define CM4_SYST_RVR   (*(volatile uint32_t *)0xE000E014UL)
#define CM4_SYST_CVR   (*(volatile uint32_t *)0xE000E018UL)
#define CM4_NVIC_ICER  ((volatile uint32_t *)0xE000E180UL)
#define CM4_NVIC_ICPR  ((volatile uint32_t *)0xE000E280UL)
#define CM4_SCB_ICSR   (*(volatile uint32_t *)0xE000ED04UL)
#define CM4_SCB_VTOR   (*(volatile uint32_t *)0xE000ED08UL)
#define CM4_SCB_AIRCR  (*(volatile uint32_t *)0xE000ED0CUL)

#define CM4_ICSR_PENDSTCLR (1UL << 25U)
#define CM4_ICSR_PENDSVCLR (1UL << 27U)
#define CM4_AIRCR_SYSRESET (0x05FA0004UL)

/* Shared NOLOAD handover buffer placed at BOARD_HANDOVER_ADDR by boot.ld / app.ld */
__attribute__((section(".handover"), used))
static uint8_t s_handover_ram[BOARD_HANDOVER_SIZE];

/* Temporary RAM backing for NVM until external SPI EEPROM or Flash-emulated NVM is wired */
static uint8_t s_nvm_ram[BOARD_NVM_SIZE];

static volatile uint32_t s_tick_ms = 0U;
static os_can_rx_cb_t    s_can_cb  = NULL;

void SysTick_Handler(void);
void SysTick_Handler(void)
{
    s_tick_ms++;
}

void os_port_init(void)
{
    /* TODO(step 1): Configure RCC clock tree (HSI 16 MHz or PLL -> e.g. 90/180 MHz, APB1 <= 45 MHz). */
    /* TODO(step 2): Configure SysTick for 1 ms tick:
     *   CM4_SYST_RVR = (SYSCLK_HZ / 1000U) - 1U;
     *   CM4_SYST_CVR = 0U;
     *   CM4_SYST_CSR = 0x07U;  // ENABLE | TICKINT | CLKSOURCE
     */
    /* TODO(step 3): Configure GPIO PA5 (Nucleo LD2 LED) and bxCAN1 pins (e.g. PB8/PB9 or PA11/PA12) + 500 kbps bit timing. */
    memset(s_nvm_ram, 0xFF, sizeof(s_nvm_ram));
}

void os_port_poll(void)
{
    /* TODO(step 4): Drain bxCAN1 RX FIFO 0 (or ISR ring buffer) and invoke s_can_cb(OS_CAN_BUS_0, &frame). */
    (void)s_can_cb;
}

uint32_t os_sys_get_tick_ms(void)
{
    return s_tick_ms;
}

void os_sys_reset(void)
{
    __asm volatile ("dsb");
    CM4_SCB_AIRCR = CM4_AIRCR_SYSRESET;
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

    /* Quiesce Cortex-M4 core before handing over to application */
    __asm volatile ("cpsid i" : : : "memory");
    CM4_SYST_CSR = 0U;
    CM4_SYST_RVR = 0U;
    CM4_SYST_CVR = 0U;

    for (uint32_t i = 0U; i < 8U; ++i) {
        CM4_NVIC_ICER[i] = 0xFFFFFFFFUL;
        CM4_NVIC_ICPR[i] = 0xFFFFFFFFUL;
    }
    CM4_SCB_ICSR = CM4_ICSR_PENDSTCLR | CM4_ICSR_PENDSVCLR;
    CM4_SCB_VTOR = start_addr;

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
    /* TODO(step 7): Reload IWDG->KR = 0xAAAA if watchdog is enabled. */
}

void os_led_set(uint8_t led_idx, bool on)
{
    /* TODO(step 3): Toggle Nucleo-F446RE LD2 (GPIOA pin 5). */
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
    /* TODO(step 4): Load frame into a free bxCAN1 TX mailbox (TIxR, TDTxR, TDLxR, TDHxR). */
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
        /* TODO(step 6): Replace RAM stub with external SPI/I2C EEPROM or backup Flash sector. */
        memcpy(dst, &s_nvm_ram[offset], len);
        return RC_OK;
    }

    /* Internal Flash is memory-mapped on STM32F446RE (direct read is safe inside os/port/). */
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
        /* TODO(step 5): Unlock STM32F4 FLASH->KEYR (0x45670123, 0xCDEF89AB), set PSIZE=x32 & PG=1,
         * program 32-bit words waiting for FLASH->SR BSY==0, check error flags, then re-lock! */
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
        /* TODO(step 5): Map [BOARD_APP_START_ADDR + offset, +len) to STM32F446RE Sectors 4..7:
         *   Sector 4: 0x08010000..0x0801FFFF ( 64 KB)
         *   Sector 5: 0x08020000..0x0803FFFF (128 KB)
         *   Sector 6: 0x08040000..0x0805FFFF (128 KB)
         *   Sector 7: 0x08060000..0x0807FFFF (128 KB)
         * NEVER allow erasing Sectors 0..3 (Bootloader)! Unlock FLASH, set SER + SNB + STRT, wait BSY==0. */
        return RC_ERR_UNSUPPORTED;
    }
    return RC_ERR_UNSUPPORTED;
}
