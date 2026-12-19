/**
 * @file board_cfg.h
 * @brief Memory map & hardware parameters for TI ARM Eval Board Template.
 *
 * Update these values from your TI MCU datasheet (e.g., TM4C123G = 256 KB Flash @ 0x00000000,
 * 32 KB SRAM @ 0x20000000; MSPM0G3507 = 128 KB Flash @ 0x00000000, 32 KB SRAM @ 0x20200000).
 */
#ifndef BOARD_CFG_H
#define BOARD_CFG_H

#define BOARD_NAME                 "ti_generic"

#define BOARD_FLASH_BASE           (0x00000000UL)
#define BOARD_BOOT_START_ADDR      (0x00000000UL)
#define BOARD_BOOT_PARTITION_SIZE  (0x00010000UL) /* 64 KB */
#define BOARD_BOOT_HEADER_ADDR     (0x0000FF80UL) /* Last 128 B of Boot partition */

#define BOARD_APP_START_ADDR       (0x00010000UL)
#define BOARD_APP_PARTITION_SIZE   (0x00030000UL) /* 192 KB */
#define BOARD_APP_HEADER_ADDR      (0x0003FF80UL) /* Last 128 B of App partition */

#define BOARD_FLASH_WRITE_ALIGN    (8U)           /* 64-bit aligned (covers ECC Flash on MSPM0/TM4C) */
#define BOARD_NVM_SIZE             (4096U)        /* Internal EEPROM or emulated NVM size */
#define BOARD_HANDOVER_SIZE        (256U)

#define BOARD_RAM_START_ADDR       (0x20000000UL)
#define BOARD_RAM_SIZE             (0x00008000UL) /* 32 KB SRAM */
#define BOARD_HANDOVER_ADDR        (0x20007F00UL) /* Top 256 B of SRAM (NOLOAD) */

#endif /* BOARD_CFG_H */
