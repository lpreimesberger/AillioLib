#include "aillio/aillio.h"
#include "fixtures_r1.h"
#include "fixtures_r2.h"
#include "mock_transport.h"
#include "test_harness.h"

#include <math.h>

TEST_CASE(test_init_rejects_auto) {
  aillio_t r;
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_AUTO), AILLIO_ERR_INVALID_ARG);
}

TEST_CASE(test_arm_levels) {
  aillio_t r;
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_IDENTIFY), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_READ), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_CONTROL), AILLIO_OK);
}

TEST_CASE(test_snapshot_requires_read_arm) {
  aillio_t r;
  aillio_snapshot_t snap;
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_snapshot(&r, &snap), AILLIO_ERR_NOT_ARMED);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_IDENTIFY), AILLIO_OK);
  EXPECT_EQ(aillio_snapshot(&r, &snap), AILLIO_ERR_NOT_ARMED);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_READ), AILLIO_OK);
  EXPECT_EQ(aillio_snapshot(&r, &snap), AILLIO_OK);
  EXPECT_EQ(snap.valid, false);
}

TEST_CASE(test_poll_requires_read_arm) {
  aillio_t r;
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_IDENTIFY), AILLIO_OK);
  EXPECT_EQ(aillio_poll(&r), AILLIO_ERR_NOT_ARMED);
}

TEST_CASE(test_poll_r2_a0_updates_snapshot) {
  aillio_t r;
  aillio_snapshot_t snap;
  uint8_t frame[64];
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  fixtures_r2_a0_key_fields(frame);
  mock_push_rx(&m, frame, 64);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_READ), AILLIO_OK);
  EXPECT_EQ(aillio_poll(&r), AILLIO_OK);
  EXPECT_EQ(aillio_snapshot(&r, &snap), AILLIO_OK);
  EXPECT_TRUE(snap.valid);
  EXPECT_NEAR(snap.bt_c, 200.0f, 0.01);
  EXPECT_EQ(snap.heater, 5);
  EXPECT_EQ(snap.fan, 6);
  EXPECT_EQ(snap.drum, 3);
  EXPECT_EQ(snap.state, AILLIO_STATE_ROASTING);
}

TEST_CASE(test_poll_r2_unknown_frame_no_update) {
  aillio_t r;
  uint8_t frame[64];
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  fixtures_r2_unknown_type(frame);
  mock_push_rx(&m, frame, 64);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_READ), AILLIO_OK);
  EXPECT_EQ(aillio_poll(&r), AILLIO_OK_NO_UPDATE);
}

TEST_CASE(test_poll_r1_status_pair_updates_snapshot) {
  aillio_t r;
  aillio_snapshot_t snap;
  uint8_t s1[64], s2[64];
  const uint8_t expect_tx[] = {0x30u, 0x01u, 0x30u, 0x03u};
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  fixtures_r1_status1_valid(s1);
  fixtures_r1_status2(s2);
  mock_push_rx(&m, s1, 64);
  mock_push_rx(&m, s2, 64);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R1), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_READ), AILLIO_OK);
  EXPECT_EQ(aillio_poll(&r), AILLIO_OK);
  EXPECT_MEMEQ(m.tx, expect_tx, sizeof(expect_tx));
  EXPECT_EQ(m.tx_len, 4);
  EXPECT_EQ(aillio_snapshot(&r, &snap), AILLIO_OK);
  EXPECT_TRUE(snap.valid);
  EXPECT_NEAR(snap.bt_c, 200.0f, 0.01);
  EXPECT_NEAR(snap.bt_ror, 12.5f, 0.01);
  EXPECT_NEAR(snap.probe_c, 195.0f, 0.01);
  EXPECT_TRUE(isnan(snap.probe_ror));
  EXPECT_EQ(snap.heater, 5);
  EXPECT_EQ(snap.fan, 6);
  EXPECT_EQ(snap.drum, 3);
  EXPECT_EQ(snap.roast_min, 5);
  EXPECT_EQ(snap.roast_sec, 30);
  EXPECT_EQ(snap.state, AILLIO_STATE_ROASTING);
  EXPECT_TRUE(r.r1_s2_valid);
  EXPECT_EQ(r.r1_s2.pht, 220);
}

TEST_CASE(test_poll_r1_invalid_status1_retains_snap) {
  aillio_t r;
  aillio_snapshot_t snap;
  uint8_t s1[64], s2[64], bad[64];
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  fixtures_r1_status1_valid(s1);
  fixtures_r1_status2(s2);
  fixtures_r1_status1_invalid(bad);
  mock_push_rx(&m, s1, 64);
  mock_push_rx(&m, s2, 64);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R1), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_READ), AILLIO_OK);
  EXPECT_EQ(aillio_poll(&r), AILLIO_OK);
  mock_clear_tx(&m);
  mock_push_rx(&m, bad, 64);
  mock_push_rx(&m, s2, 64);
  EXPECT_EQ(aillio_poll(&r), AILLIO_OK_NO_UPDATE);
  EXPECT_EQ(m.tx_len, 4);
  EXPECT_EQ(m.tx[0], 0x30);
  EXPECT_EQ(m.tx[1], 0x01);
  EXPECT_EQ(m.tx[2], 0x30);
  EXPECT_EQ(m.tx[3], 0x03);
  EXPECT_EQ(aillio_snapshot(&r, &snap), AILLIO_OK);
  EXPECT_TRUE(snap.valid);
  EXPECT_NEAR(snap.bt_c, 200.0f, 0.01);
  EXPECT_EQ(snap.heater, 5);
}

TEST_CASE(test_control_requires_arm) {
  aillio_t r;
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_READ), AILLIO_OK);
  EXPECT_EQ(aillio_heater_step(&r, +1), AILLIO_ERR_NOT_ARMED);
  EXPECT_EQ(aillio_prs(&r), AILLIO_ERR_NOT_ARMED);
  EXPECT_EQ(m.tx_len, 0);
}

TEST_CASE(test_heater_step_rate_limited) {
  aillio_t r;
  uint8_t frame[64];
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  fixtures_r2_a0_key_fields(frame);
  mock_push_rx(&m, frame, 64);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_CONTROL), AILLIO_OK);
  EXPECT_EQ(aillio_poll(&r), AILLIO_OK);
  mock_clear_tx(&m);
  EXPECT_EQ(aillio_heater_step(&r, +1), AILLIO_OK);
  EXPECT_EQ(aillio_heater_step(&r, +1), AILLIO_ERR_RATE_LIMITED);
  EXPECT_EQ(m.tx_len, AILLIO_R2_CMD_LEN);
}

TEST_CASE(test_heater_step_out_of_range) {
  aillio_t r;
  uint8_t frame[64];
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  fixtures_r2_a0_key_fields(frame);
  frame[50] = 14u; /* heater at R2 max */
  mock_push_rx(&m, frame, 64);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_CONTROL), AILLIO_OK);
  EXPECT_EQ(aillio_poll(&r), AILLIO_OK);
  mock_clear_tx(&m);
  EXPECT_EQ(aillio_heater_step(&r, +1), AILLIO_ERR_OUT_OF_RANGE);
  EXPECT_EQ(m.tx_len, 0);
}

TEST_CASE(test_r2_drum_set_synthesizes_steps) {
  aillio_t r;
  uint8_t frame[64];
  uint8_t plus[AILLIO_R2_CMD_LEN];
  mock_transport_t m;
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  fixtures_r2_a0_key_fields(frame); /* drum=3 */
  mock_push_rx(&m, frame, 64);
  EXPECT_EQ(aillio_r2_encode_drum_step(+1, plus), AILLIO_OK);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_CONTROL), AILLIO_OK);
  EXPECT_EQ(aillio_poll(&r), AILLIO_OK);
  mock_clear_tx(&m);
  EXPECT_EQ(aillio_drum_set(&r, 5), AILLIO_OK);
  EXPECT_EQ(m.tx_len, 2u * AILLIO_R2_CMD_LEN);
  EXPECT_MEMEQ(m.tx, plus, AILLIO_R2_CMD_LEN);
  EXPECT_MEMEQ(m.tx + AILLIO_R2_CMD_LEN, plus, AILLIO_R2_CMD_LEN);
  EXPECT_EQ(m.now, AILLIO_STEP_GAP_MS);
  EXPECT_EQ(r.snap.drum, 5);
}

TEST_CASE(test_r1_drum_set_absolute) {
  aillio_t r;
  mock_transport_t m;
  const uint8_t expect_tx[] = {0x32u, 0x01u, 0x05u, 0x00u};
  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R1), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_CONTROL), AILLIO_OK);
  EXPECT_EQ(aillio_drum_set(&r, 5), AILLIO_OK);
  EXPECT_MEMEQ(m.tx, expect_tx, sizeof(expect_tx));
  EXPECT_EQ(m.tx_len, 4);
}
