/**
 * @file os_hooks.h
 * @brief Application/Bootloader lifecycle hooks called by the OS cooperative scheduler.
 *
 * The OS owns main(). Both boot/ and app/ implement these three functions.
 */
#ifndef OS_HOOKS_H
#define OS_HOOKS_H

/** Called once after os_port_init() completes. */
void os_app_init(void);

/** Called once every 1 ms tick from cooperative scheduler context (not raw ISR). */
void os_app_runnable_1ms(void);

/** Called continuously in the background loop between ticks. */
void os_app_runnable_idle(void);

#endif /* OS_HOOKS_H */
