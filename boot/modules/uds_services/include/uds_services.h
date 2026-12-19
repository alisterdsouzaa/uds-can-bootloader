/**
 * @file uds_services.h
 * @brief Standard ISO 14229-1 Bootloader UDS Service Handlers table.
 */
#ifndef BOOT_UDS_SERVICES_H
#define BOOT_UDS_SERVICES_H

#include "uds_core.h"

/** Return pointer to the bootloader's UDS service table and its entry count. */
const uds_service_entry_t *uds_services_get_table(uint32_t *count_out);

#endif /* BOOT_UDS_SERVICES_H */
