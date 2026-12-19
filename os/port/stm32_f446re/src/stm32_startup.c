/**
 * @file stm32_startup.c
 * @brief Minimal C11 startup & Cortex-M4 vector table for STM32F446RE (zero vendor SDK dependency).
 */
#include <stdint.h>

extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

extern int main(void);

void Reset_Handler(void);
void Default_Handler(void);
void SysTick_Handler(void) __attribute__((weak, alias("Default_Handler")));
void CAN1_RX0_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));

typedef void (*isr_fn_t)(void);

/* Minimal Cortex-M4 core vector table (extend with IRQ entries as you enable peripherals). */
__attribute__((section(".isr_vector"), used))
const uint32_t g_isr_vector[] = {
    (uint32_t)&_estack,               /* 0: Initial Main Stack Pointer */
    (uint32_t)Reset_Handler,          /* 1: Reset */
    (uint32_t)Default_Handler,        /* 2: NMI */
    (uint32_t)Default_Handler,        /* 3: HardFault */
    (uint32_t)Default_Handler,        /* 4: MemManage */
    (uint32_t)Default_Handler,        /* 5: BusFault */
    (uint32_t)Default_Handler,        /* 6: UsageFault */
    0U, 0U, 0U, 0U,                   /* 7..10: Reserved */
    (uint32_t)Default_Handler,        /* 11: SVCall */
    (uint32_t)Default_Handler,        /* 12: DebugMonitor */
    0U,                               /* 13: Reserved */
    (uint32_t)Default_Handler,        /* 14: PendSV */
    (uint32_t)SysTick_Handler         /* 15: SysTick */
    /* TODO(step 3): Expand IRQ entries up to CAN1_RX0 (IRQ #20 -> vector index 36) when enabling bxCAN IRQ */
};

void Reset_Handler(void)
{
    /* Copy .data from Flash to SRAM */
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* Zero .bss (note: .handover NOLOAD section is intentionally untouched!) */
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0U;
    }

    /* Enable Cortex-M4 FPU (CP10 & CP11 full access) since we compile with -mfpu=fpv4-sp-d16 */
    volatile uint32_t *const cpacr = (volatile uint32_t *)0xE000ED88UL;
    *cpacr |= (0xFUL << 20U);
    __asm volatile ("dsb");
    __asm volatile ("isb");

    (void)main();

    for (;;) {
        __asm volatile ("wfi");
    }
}

void Default_Handler(void)
{
    for (;;) {
        /* Trap unexpected faults for debugger inspection */
    }
}
