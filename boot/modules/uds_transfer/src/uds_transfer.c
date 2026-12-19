/**
 * @file uds_transfer.c
 * @brief UDS Flash Download (0x34/0x36/0x37) skeleton — follow boot/modules/uds_transfer/GUIDE.md.
 */
#include "crc32.h"
#include "img_header.h"
#include "lbt.h"
#include "os_api.h"
#include "uds_transfer.h"

#include <string.h>

typedef struct {
    bool     active;
    uint8_t  lbt_block;
    uint32_t start_addr;
    uint32_t total_size;
    uint32_t bytes_written;
    uint8_t  expected_bsc;
    uint8_t  align_buf[16];
    uint32_t align_fill;
} uds_xfer_ctx_t;

static uds_xfer_ctx_t s_xfer;

void uds_transfer_init(void)
{
    memset(&s_xfer, 0, sizeof(s_xfer));
}

uds_nrc_t uds_transfer_erase_memory(uint32_t address, uint32_t size)
{
    /* TODO(step 1):
     *   1. Find block = lbt_find_block_by_addr(address); reject if invalid or !lbt_is_range_in_block(block, address, size)
     *      -> return UDS_NRC_REQUEST_OUT_OF_RANGE (0x31).
     *   2. Query os_storage_get_info(OS_SD_FLASH_APP, &info) and compute offset = address - info.base_addr.
     *   3. Call os_storage_erase(OS_SD_FLASH_APP, offset, size); map error to UDS_NRC_GENERAL_PROGRAMMING_FAILURE (0x72). */
    UNUSED(address);
    UNUSED(size);
    return UDS_NRC_CONDITIONS_NOT_CORRECT;
}

uds_nrc_t uds_transfer_request_download(uint8_t   data_fmt,
                                        uint8_t   addr_len_fmt,
                                        uint32_t  address,
                                        uint32_t  size,
                                        uint16_t *max_block_len_out)
{
    /* TODO(step 2):
     *   1. Reject if s_xfer.active -> UDS_NRC_CONDITIONS_NOT_CORRECT (0x22).
     *   2. Verify data_fmt == UDS_TRANSFER_DATA_FMT_ID and addr_len_fmt == UDS_TRANSFER_ADDR_LEN_FMT
     *      -> else UDS_NRC_REQUEST_OUT_OF_RANGE (0x31).
     *   3. Validate address & size via lbt_find_block_by_addr() + lbt_is_range_in_block()
     *      -> else UDS_NRC_REQUEST_OUT_OF_RANGE (0x31).
     *   4. Query os_storage_get_info(OS_SD_FLASH_APP, &info) and check alignment of `address`
     *      -> else UDS_NRC_UPLOAD_DOWNLOAD_NOT_ACCEPTED (0x70).
     *   5. Initialize s_xfer (active = true, expected_bsc = 1, bytes_written = 0, align_fill = 0),
     *      set *max_block_len_out = UDS_TRANSFER_MAX_BLOCK_LEN, return UDS_NRC_OK. */
    UNUSED(data_fmt);
    UNUSED(addr_len_fmt);
    UNUSED(address);
    UNUSED(size);
    UNUSED(max_block_len_out);
    return UDS_NRC_UPLOAD_DOWNLOAD_NOT_ACCEPTED;
}

uds_nrc_t uds_transfer_data(uint8_t bsc, const uint8_t *data, uint16_t data_len)
{
    /* TODO(step 3):
     *   1. If !s_xfer.active -> UDS_NRC_REQUEST_SEQUENCE_ERROR (0x24).
     *   2. If data == NULL || data_len == 0 || (data_len + 2U) > UDS_TRANSFER_MAX_BLOCK_LEN -> UDS_NRC_INCORRECT_MSG_LEN (0x13).
     *   3. Check bsc == s_xfer.expected_bsc -> else UDS_NRC_WRONG_BLOCK_SEQ_COUNTER (0x73).
     *   4. Check data_len <= (s_xfer.total_size - s_xfer.bytes_written) -> else UDS_NRC_TRANSFER_DATA_SUSPENDED (0x71).
     *   5. Write via os_storage_write(OS_SD_FLASH_APP, offset, ...) respecting info.write_align_bytes
     *      (buffer any trailing unaligned bytes in s_xfer.align_buf for the next chunk or 0x37 pad-flush).
     *   6. Advance s_xfer.bytes_written += data_len and wrap s_xfer.expected_bsc = (uint8_t)(s_xfer.expected_bsc + 1U)
     *      (note: 0xFF wraps to 0x00 per ISO 14229-1!). */
    UNUSED(bsc);
    UNUSED(data);
    UNUSED(data_len);
    return UDS_NRC_REQUEST_SEQUENCE_ERROR;
}

uds_nrc_t uds_transfer_exit(void)
{
    /* TODO(step 4):
     *   1. If !s_xfer.active -> UDS_NRC_REQUEST_SEQUENCE_ERROR (0x24).
     *   2. If s_xfer.bytes_written != s_xfer.total_size -> reset active = false, return UDS_NRC_CONDITIONS_NOT_CORRECT (0x22).
     *   3. If s_xfer.align_fill > 0 -> pad remaining bytes in align_buf with info.erased_byte (0xFF) and flush write!
     *   4. Set s_xfer.active = false, return UDS_NRC_OK. */
    return UDS_NRC_REQUEST_SEQUENCE_ERROR;
}

uds_nrc_t uds_transfer_check_memory(uint32_t address, uint32_t size, uint32_t expected_crc32, bool *valid_out)
{
    /* TODO(step 5):
     *   1. Validate [address, address + size) against LBT -> else UDS_NRC_REQUEST_OUT_OF_RANGE (0x31).
     *   2. Compute streaming crc32_init() -> loop os_storage_read(OS_SD_FLASH_APP, chunk[256], ...) -> crc32_update()
     *      -> crc32_final().
     *   3. Set *valid_out = (computed == expected_crc32) and return UDS_NRC_OK. */
    UNUSED(address);
    UNUSED(size);
    UNUSED(expected_crc32);
    if (valid_out != NULL) {
        *valid_out = false;
    }
    return UDS_NRC_CONDITIONS_NOT_CORRECT;
}

uds_nrc_t uds_transfer_check_dependencies(bool *valid_out)
{
    /* TODO(step 6):
     *   Read 128-byte app header from OS_SD_APP_HEADER, validate with img_header_validate_raw(),
     *   verify image CRC-32 with streaming os_storage_read(OS_SD_FLASH_APP, ...), and check
     *   os_sys_validate_app_entry(hdr.startup.start_addr, hdr.startup.image_len). */
    if (valid_out != NULL) {
        *valid_out = false;
    }
    return UDS_NRC_OK;
}

bool uds_transfer_is_active(void)
{
    return s_xfer.active;
}
