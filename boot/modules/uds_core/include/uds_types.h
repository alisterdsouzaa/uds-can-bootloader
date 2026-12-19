/**
 * @file uds_types.h
 * @brief Standard ISO 14229-1 UDS Service IDs (SIDs), Sessions, and Negative Response Codes (NRCs).
 */
#ifndef BOOT_UDS_TYPES_H
#define BOOT_UDS_TYPES_H

#include "platform_types.h"

/** Diagnostic Session IDs (0x10 sub-functions). */
typedef enum {
    UDS_SESSION_DEFAULT     = 0x01U,
    UDS_SESSION_PROGRAMMING = 0x02U,
    UDS_SESSION_EXTENDED    = 0x03U
} uds_session_t;

/** Supported UDS Service Identifiers (ISO 14229-1). */
typedef enum {
    UDS_SID_DIAG_SESSION_CTRL = 0x10U,
    UDS_SID_ECU_RESET         = 0x11U,
    UDS_SID_READ_DATA_BY_ID   = 0x22U,
    UDS_SID_SECURITY_ACCESS   = 0x27U,
    UDS_SID_COMM_CONTROL      = 0x28U,
    UDS_SID_WRITE_DATA_BY_ID  = 0x2EU,
    UDS_SID_ROUTINE_CONTROL   = 0x31U,
    UDS_SID_REQUEST_DOWNLOAD  = 0x34U,
    UDS_SID_TRANSFER_DATA     = 0x36U,
    UDS_SID_REQUEST_XFER_EXIT = 0x37U,
    UDS_SID_TESTER_PRESENT    = 0x3EU,
    UDS_SID_CTRL_DTC_SETTING  = 0x85U
} uds_sid_t;

/** Standard ISO 14229-1 Negative Response Codes (NRCs). */
typedef enum {
    UDS_NRC_OK                             = 0x00U,
    UDS_NRC_GENERAL_REJECT                 = 0x10U,
    UDS_NRC_SERVICE_NOT_SUPPORTED          = 0x11U,
    UDS_NRC_SUBFUNC_NOT_SUPPORTED          = 0x12U,
    UDS_NRC_INCORRECT_MSG_LEN              = 0x13U,
    UDS_NRC_RESPONSE_TOO_LONG              = 0x14U,
    UDS_NRC_CONDITIONS_NOT_CORRECT         = 0x22U,
    UDS_NRC_REQUEST_SEQUENCE_ERROR         = 0x24U,
    UDS_NRC_REQUEST_OUT_OF_RANGE           = 0x31U,
    UDS_NRC_SECURITY_ACCESS_DENIED         = 0x33U,
    UDS_NRC_INVALID_KEY                    = 0x35U,
    UDS_NRC_EXCEEDED_NUM_ATTEMPTS          = 0x36U,
    UDS_NRC_TIME_DELAY_NOT_EXPIRED         = 0x37U,
    UDS_NRC_UPLOAD_DOWNLOAD_NOT_ACCEPTED   = 0x70U,
    UDS_NRC_TRANSFER_DATA_SUSPENDED        = 0x71U,
    UDS_NRC_GENERAL_PROGRAMMING_FAILURE    = 0x72U,
    UDS_NRC_WRONG_BLOCK_SEQ_COUNTER        = 0x73U,
    UDS_NRC_RESPONSE_PENDING               = 0x78U,
    UDS_NRC_SUBFUNC_NOT_SUPP_IN_SESSION    = 0x7EU,
    UDS_NRC_SERVICE_NOT_SUPP_IN_SESSION    = 0x7FU
} uds_nrc_t;

#define UDS_SUPPRESS_POS_RESP_BIT (0x80U)
#define UDS_SUBFUNC_MASK          (0x7FU)
#define UDS_POS_RESP_OFFSET       (0x40U)
#define UDS_NEG_RESP_SID          (0x7FU)

#endif /* BOOT_UDS_TYPES_H */
