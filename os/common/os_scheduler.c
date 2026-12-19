/**
 * @file os_scheduler.c
 * @brief Hardware-independent cooperative scheduler shared by all boards.
 */
#include "os_api.h"

static uint32_t s_last_tick_ms = 0U;

void os_scheduler_step(void)
{
    os_port_poll();

    uint32_t now = os_sys_get_tick_ms();
    while ((uint32_t)(now - s_last_tick_ms) > 0U) {
        s_last_tick_ms++;
        os_app_runnable_1ms();
    }

    os_app_runnable_idle();
    os_sys_watchdog_kick();
}

void os_scheduler_run(void)
{
    os_port_init();
    s_last_tick_ms = os_sys_get_tick_ms();
    os_app_init();

#if defined(BOARD_HOST_SIM)
    /* On PC simulator run a few demo steps then exit cleanly if invoked standalone. */
    for (uint32_t i = 0U; i < 10U; ++i) {
        os_scheduler_step();
    }
#else
    for (;;) {
        os_scheduler_step();
    }
#endif
}
