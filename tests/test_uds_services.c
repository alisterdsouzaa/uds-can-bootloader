/**
 * @file test_uds_services.c
 * @brief Unit tests for uds_core, uds_security, and uds_services (enable TEST_ENABLE_UDS_SERVICES=1).
 */
#include "boot_core.h"
#include "host_sim.h"
#include "mini_test.h"
#include "test_config.h"
#include "uds_core.h"
#include "uds_security.h"

#if TEST_ENABLE_UDS_SERVICES
static bool send_sf_and_get_resp(uint32_t req_id, const uint8_t *req, uint8_t req_len, os_can_frame_t *resp_out)
{
    os_can_frame_t f;
    memset(&f, 0xAA, sizeof(f));
    f.id          = req_id;
    f.dlc         = 8U;
    f.is_extended = false;
    f.data[0]     = req_len;
    memcpy(&f.data[1], req, req_len);

    (void)host_sim_inject_can_rx(OS_CAN_BUS_0, &f);
    os_scheduler_step();
    return host_sim_pop_can_tx(OS_CAN_BUS_0, resp_out);
}

static void test_uds_sessions_security_and_suppression(void)
{
    os_can_frame_t resp;
    host_sim_reset_all();
    boot_core_init();

    /* 1. Unknown SID physically -> NRC 0x11; functionally -> suppressed! */
    const uint8_t bad_sid[1] = { 0x99U };
    TEST_ASSERT(send_sf_and_get_resp(UDS_CAN_ID_PHYS_REQ, bad_sid, 1U, &resp));
    TEST_ASSERT_EQ_U32(resp.data[1], 0x7FU);
    TEST_ASSERT_EQ_U32(resp.data[3], (uint32_t)UDS_NRC_SERVICE_NOT_SUPPORTED);
    TEST_ASSERT(!send_sf_and_get_resp(UDS_CAN_ID_FUNC_REQ, bad_sid, 1U, &resp));

    /* 2. 0x10 02 from Default -> NRC 0x7E */
    const uint8_t prog_req[2] = { 0x10U, 0x02U };
    TEST_ASSERT(send_sf_and_get_resp(UDS_CAN_ID_PHYS_REQ, prog_req, 2U, &resp));
    TEST_ASSERT_EQ_U32(resp.data[3], (uint32_t)UDS_NRC_SUBFUNC_NOT_SUPP_IN_SESSION);

    /* 3. Enter Extended (0x10 03) -> short 0x27 02 without seed must return NRC 0x13 (NOT 0x24)! */
    const uint8_t ext_req[2] = { 0x10U, 0x03U };
    TEST_ASSERT(send_sf_and_get_resp(UDS_CAN_ID_PHYS_REQ, ext_req, 2U, &resp));
    TEST_ASSERT_EQ_U32(resp.data[1], 0x50U);

    const uint8_t short_key[3] = { 0x27U, 0x02U, 0x00U };
    TEST_ASSERT(send_sf_and_get_resp(UDS_CAN_ID_PHYS_REQ, short_key, 3U, &resp));
    TEST_ASSERT_EQ_U32(resp.data[3], (uint32_t)UDS_NRC_INCORRECT_MSG_LEN);

    /* 4. S3 timeout after 5000 ms returns to Default session */
    host_sim_advance_ms(UDS_S3_SERVER_TIMEOUT_MS + 10U);
    os_scheduler_step();
    TEST_ASSERT_EQ_U32((uint32_t)uds_core_get_session(), (uint32_t)UDS_SESSION_DEFAULT);
}
#endif

void run_suite_uds_services(void)
{
#if TEST_ENABLE_UDS_SERVICES
    RUN_TEST(test_uds_sessions_security_and_suppression);
#endif
}
