/**
 * @file board_cfg.h
 * @brief Memory map & hardware parameters for PC Host Simulator (BOARD=host_sim).
 */
#ifndef BOARD_CFG_H
#define BOARD_CFG_H

#define BOARD_NAME                 "host_sim"

/* Virtual Flash layout (mirrors STM32F446RE 512 KB layout for realistic testing) */
#define BOARD_FLASH_BASE           (0x08000000UL)
#define BOARD_BOOT_START_ADDR      (0x08000000UL)
#define BOARD_BOOT_PARTITION_SIZE  (0x00010000UL) /* 64 KB */
#define BOARD_BOOT_HEADER_ADDR     (0x0800FF80UL)

#define BOARD_APP_START_ADDR       (0x08010000UL)
#define BOARD_APP_PARTITION_SIZE   (0x00070000UL) /* 448 KB */
#define BOARD_APP_HEADER_ADDR      (0x0807FF80UL)

#define BOARD_FLASH_WRITE_ALIGN    (4U)           /* 4-byte write alignment */
#define BOARD_NVM_SIZE             (4096U)        /* 4 KB simulated NVM/EEPROM */
#define BOARD_HANDOVER_SIZE        (256U)

#define BOARD_RAM_START_ADDR       (0x20000000UL)
#define BOARD_RAM_SIZE             (0x00020000UL)

#endif /* BOARD_CFG_H */
