/**
 * @file boot_hooks.c
 * @brief Connects os/ lifecycle hooks to boot_core (linked into boot image, omitted in unit tests).
 */
#include "boot_core.h"
#include "os_hooks.h"

void os_app_init(void)
{
    boot_core_init();
}

void os_app_runnable_1ms(void)
{
    boot_core_tick_1ms();
}

void os_app_runnable_idle(void)
{
    boot_core_runnable_idle();
}
