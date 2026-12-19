/**
 * @file uds_transfer.h
 * @brief UDS Flash Download & Verification Engine (0x34, 0x36, 0x37, plus Erase & CheckMemory helpers).
 */
#ifndef BOOT_UDS_TRANSFER_H
#define BOOT_UDS_TRANSFER_H

#include "uds_cfg.h"
#include "uds_types.h"

/** Reset all transfer state (called on init, session change, or S3 timeout). */
void uds_transfer_init(void);

/** Handle 0x34 RequestDownload. Writes `max_block_len_out` on UDS_NRC_OK. */
uds_nrc_t uds_transfer_request_download(uint8_t   data_fmt,
                                        uint8_t   addr_len_fmt,
                                        uint32_t  address,
                                        uint32_t  size,
                                        uint16_t *max_block_len_out);

/** Handle 0x36 TransferData for one block sequence counter + payload chunk. */
uds_nrc_t uds_transfer_data(uint8_t bsc, const uint8_t *data, uint16_t data_len);

/** Handle 0x37 RequestTransferExit (validates exact byte count received & flushes alignment tail). */
uds_nrc_t uds_transfer_exit(void);

/** Erase a Flash range validated against LBT (called by 0x31 01 FF00 EraseMemory). */
uds_nrc_t uds_transfer_erase_memory(uint32_t address, uint32_t size);

/** Verify CRC-32 of a programmed range against expected CRC (called by 0x31 01 0202 CheckMemory). */
uds_nrc_t uds_transfer_check_memory(uint32_t address, uint32_t size, uint32_t expected_crc32, bool *valid_out);

/** Check overall programming dependencies (valid signed App header + CRC; called by 0x31 01 FF01). */
uds_nrc_t uds_transfer_check_dependencies(bool *valid_out);

/** Returns true if a download is currently active between 0x34 and 0x37. */
bool uds_transfer_is_active(void);

#endif /* BOOT_UDS_TRANSFER_H */
