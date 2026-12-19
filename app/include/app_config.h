/**
 * @file app_config.h
 * @brief Minimal application configuration constants.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#define APP_CAN_ID_PHYS_REQ   (0x7E0UL)
#define APP_CAN_ID_PHYS_RESP  (0x7E8UL)
#define APP_CAN_ID_HEARTBEAT  (0x501UL)
#define APP_HEARTBEAT_MS      (500U)
#define APP_RESET_DELAY_MS    (20U)

#endif /* APP_CONFIG_H */
