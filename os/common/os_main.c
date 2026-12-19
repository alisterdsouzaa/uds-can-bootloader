/**
 * @file os_main.c
 * @brief Entry point owned by os/ — linked into boot and app firmware (omitted in unit tests).
 */
#include "os_api.h"

int main(void)
{
    os_scheduler_run();
    return 0;
}
