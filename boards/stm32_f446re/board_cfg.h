/**
 * @file board_cfg.h
 * @brief Memory map & hardware parameters for STM32 Nucleo-F446RE.
 *
 * STM32F446RE Internal Flash Sectors (512 KB total):
 *   Sector 0..3 : 4 x  16 KB =  64 KB -> 0x08000000..0x0800FFFF (Bootloader)
 *   Sector 4    : 1 x  64 KB =  64 KB -> 0x08010000..0x0801FFFF (Application start)
 *   Sector 5..7 : 3 x 128 KB = 384 KB -> 0x08020000..0x0807FFFF (Application cont.)
 */
#ifndef BOARD_CFG_H
#define BOARD_CFG_H

#define BOARD_NAME                 "stm32_f446re"

#define BOARD_FLASH_BASE           (0x08000000UL)
#define BOARD_BOOT_START_ADDR      (0x08000000UL)
#define BOARD_BOOT_PARTITION_SIZE  (0x00010000UL) /* 64 KB (Sectors 0..3) */
#define BOARD_BOOT_HEADER_ADDR     (0x0800FF80UL) /* Last 128 B of Sector 3 */

#define BOARD_APP_START_ADDR       (0x08010000UL)
#define BOARD_APP_PARTITION_SIZE   (0x00070000UL) /* 448 KB (Sectors 4..7) */
#define BOARD_APP_HEADER_ADDR      (0x0807FF80UL) /* Last 128 B of Sector 7 */

#define BOARD_FLASH_WRITE_ALIGN    (4U)           /* 32-bit Flash programming @ 2.7-3.6V */
#define BOARD_NVM_SIZE             (4096U)        /* Simulated/external EEPROM backing size */
#define BOARD_HANDOVER_SIZE        (256U)

#define BOARD_RAM_START_ADDR       (0x20000000UL)
#define BOARD_RAM_SIZE             (0x00020000UL) /* 128 KB SRAM */
#define BOARD_HANDOVER_ADDR        (0x2001FF00UL) /* Top 256 B of SRAM (NOLOAD) */

#endif /* BOARD_CFG_H */
