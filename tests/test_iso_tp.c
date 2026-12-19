/**
 * @file test_iso_tp.c
 * @brief Unit tests for boot/modules/iso_tp (enable TEST_ENABLE_ISO_TP=1 once implemented).
 */
#include "host_sim.h"
#include "iso_tp.h"
#include "mini_test.h"
#include "test_config.h"

#if TEST_ENABLE_ISO_TP
static uint8_t  s_rx_payload[ISOTP_RX_BUF_SIZE];
static uint16_t s_rx_len = 0U;
static bool     s_rx_func = false;
static uint32_t s_rx_cnt = 0U;

static void on_isotp_rx(const uint8_t *data, uint16_t len, bool is_functional)
{
    memcpy(s_rx_payload, data, len);
    s_rx_len  = len;
    s_rx_func = is_functional;
    s_rx_cnt++;
}

static void test_isotp_single_frame_rx_tx(void)
{
    host_sim_reset_all();
    s_rx_cnt = 0U;
    TEST_ASSERT(iso_tp_init(OS_CAN_BUS_0, on_isotp_rx) == RC_OK);

    /* Inject physical SF: [02, 10, 01, AA, AA, AA, AA, AA] */
    os_can_frame_t rx = { .id = UDS_CAN_ID_PHYS_REQ, .dlc = 8U, .is_extended = false,
                          .data = { 0x02, 0x10, 0x01, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA } };
    TEST_ASSERT(host_sim_inject_can_rx(OS_CAN_BUS_0, &rx) == RC_OK);
    os_port_poll();

    TEST_ASSERT_EQ_U32(s_rx_cnt, 1U);
    TEST_ASSERT_EQ_U32(s_rx_len, 2U);
    TEST_ASSERT(!s_rx_func);
    TEST_ASSERT_EQ_U32(s_rx_payload[0], 0x10U);

    /* Transmit SF response and verify 8-byte padding */
    const uint8_t resp[2] = { 0x50U, 0x01U };
    TEST_ASSERT(iso_tp_send(resp, 2U) == RC_OK);
    os_can_frame_t tx;
    TEST_ASSERT(host_sim_pop_can_tx(OS_CAN_BUS_0, &tx));
    TEST_ASSERT_EQ_U32(tx.id, UDS_CAN_ID_PHYS_RESP);
    TEST_ASSERT_EQ_U32(tx.dlc, 8U);
    TEST_ASSERT_EQ_U32(tx.data[0], 0x02U);
    TEST_ASSERT_EQ_U32(tx.data[1], 0x50U);
    TEST_ASSERT_EQ_U32(tx.data[7], ISOTP_TX_PAD_BYTE);
}

static void test_isotp_multiframe_rx_reassembly(void)
{
    host_sim_reset_all();
    s_rx_cnt = 0U;
    TEST_ASSERT(iso_tp_init(OS_CAN_BUS_0, on_isotp_rx) == RC_OK);

    /* 12-byte payload = FF (6B) + CF1 (6B) */
    os_can_frame_t ff = { .id = UDS_CAN_ID_PHYS_REQ, .dlc = 8U, .is_extended = false,
                          .data = { 0x10, 0x0C, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06 } };
    TEST_ASSERT(host_sim_inject_can_rx(OS_CAN_BUS_0, &ff) == RC_OK);
    os_port_poll();

    /* Expect FlowControl(CTS) from ECU */
    os_can_frame_t fc;
    TEST_ASSERT(host_sim_pop_can_tx(OS_CAN_BUS_0, &fc));
    TEST_ASSERT_EQ_U32(fc.data[0], 0x30U);

    os_can_frame_t cf = { .id = UDS_CAN_ID_PHYS_REQ, .dlc = 8U, .is_extended = false,
                          .data = { 0x21, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0xAA } };
    TEST_ASSERT(host_sim_inject_can_rx(OS_CAN_BUS_0, &cf) == RC_OK);
    os_port_poll();

    TEST_ASSERT_EQ_U32(s_rx_cnt, 1U);
    TEST_ASSERT_EQ_U32(s_rx_len, 12U);
    TEST_ASSERT_EQ_U32(s_rx_payload[11], 0x0CU);
}
#endif

void run_suite_iso_tp(void)
{
#if TEST_ENABLE_ISO_TP
    RUN_TEST(test_isotp_single_frame_rx_tx);
    RUN_TEST(test_isotp_multiframe_rx_reassembly);
#endif
}
