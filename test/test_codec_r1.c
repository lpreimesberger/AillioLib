#include "test_harness.h"
#include "aillio/r1.h"
#include "fixtures_r1.h"

TEST_CASE(test_r1_encode_info1) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_info1(out, &len), AILLIO_OK);
  EXPECT_EQ(len, 2u);
  const uint8_t exp[2] = {0x30, 0x02};
  EXPECT_MEMEQ(out, exp, 2);
}

TEST_CASE(test_r1_encode_info2) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_info2(out, &len), AILLIO_OK);
  EXPECT_EQ(len, 2u);
  const uint8_t exp[2] = {0x89, 0x01};
  EXPECT_MEMEQ(out, exp, 2);
}

TEST_CASE(test_r1_encode_status1) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_status1(out, &len), AILLIO_OK);
  EXPECT_EQ(len, 2u);
  const uint8_t exp[2] = {0x30, 0x01};
  EXPECT_MEMEQ(out, exp, 2);
}

TEST_CASE(test_r1_encode_status2) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_status2(out, &len), AILLIO_OK);
  EXPECT_EQ(len, 2u);
  const uint8_t exp[2] = {0x30, 0x03};
  EXPECT_MEMEQ(out, exp, 2);
}

TEST_CASE(test_r1_encode_prs) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_prs(out, &len), AILLIO_OK);
  EXPECT_EQ(len, 4u);
  const uint8_t exp[4] = {0x30, 0x01, 0x00, 0x00};
  EXPECT_MEMEQ(out, exp, 4);
}

TEST_CASE(test_r1_encode_fan_plus) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_fan_step(+1, out, &len), AILLIO_OK);
  EXPECT_EQ(len, 4u);
  const uint8_t exp[4] = {0x31, 0x01, 0xAA, 0xAA};
  EXPECT_MEMEQ(out, exp, 4);
}

TEST_CASE(test_r1_encode_fan_minus) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_fan_step(-1, out, &len), AILLIO_OK);
  EXPECT_EQ(len, 4u);
  const uint8_t exp[4] = {0x31, 0x02, 0xAA, 0xAA};
  EXPECT_MEMEQ(out, exp, 4);
}

TEST_CASE(test_r1_encode_heater_plus) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_heater_step(+1, out, &len), AILLIO_OK);
  EXPECT_EQ(len, 4u);
  const uint8_t exp[4] = {0x34, 0x01, 0xAA, 0xAA};
  EXPECT_MEMEQ(out, exp, 4);
}

TEST_CASE(test_r1_encode_heater_minus) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_heater_step(-1, out, &len), AILLIO_OK);
  EXPECT_EQ(len, 4u);
  const uint8_t exp[4] = {0x34, 0x02, 0xAA, 0xAA};
  EXPECT_MEMEQ(out, exp, 4);
}

TEST_CASE(test_r1_encode_drum_set_5) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_drum_set(5, out, &len), AILLIO_OK);
  EXPECT_EQ(len, 4u);
  const uint8_t exp[4] = {0x32, 0x01, 0x05, 0x00};
  EXPECT_MEMEQ(out, exp, 4);
}

TEST_CASE(test_r1_encode_step_invalid_delta) {
  uint8_t out[4];
  size_t len = 0;
  EXPECT_EQ(aillio_r1_encode_fan_step(0, out, &len), AILLIO_ERR_INVALID_ARG);
  EXPECT_EQ(aillio_r1_encode_heater_step(2, out, &len), AILLIO_ERR_INVALID_ARG);
}

TEST_CASE(test_r1_parse_status1_valid) {
  uint8_t frame[64];
  aillio_r1_status1_t st;
  fixtures_r1_status1_valid(frame);
  EXPECT_EQ(aillio_r1_parse_status1(frame, &st), AILLIO_OK);
  EXPECT_NEAR(st.bt, 200.0f, 1e-5);
  EXPECT_NEAR(st.bt_ror, 12.5f, 1e-5);
  EXPECT_NEAR(st.dt, 195.0f, 1e-5);
  EXPECT_NEAR(st.exitt, 180.0f, 1e-5);
  EXPECT_EQ(st.roast_min, 5u);
  EXPECT_EQ(st.roast_sec, 30u);
  EXPECT_EQ(st.fan, 6u);
  EXPECT_EQ(st.heater, 5u);
  EXPECT_EQ(st.drum, 3u);
  EXPECT_EQ(st.state, 0x06u);
  EXPECT_NEAR(st.irt, 90.0f, 1e-5);
  EXPECT_NEAR(st.pcbt, 45.0f, 1e-5);
  EXPECT_EQ(st.validity, 0x0Au);
  EXPECT_EQ(st.fan_rpm, 2400);
  EXPECT_EQ(st.voltage, 230);
  EXPECT_EQ(st.coil_fan, 1500);
}

TEST_CASE(test_r1_parse_status1_invalid_no_update) {
  uint8_t frame[64];
  aillio_r1_status1_t st;
  memset(&st, 0xA5, sizeof(st));
  aillio_r1_status1_t before = st;
  fixtures_r1_status1_invalid(frame);
  EXPECT_EQ(aillio_r1_parse_status1(frame, &st), AILLIO_OK_NO_UPDATE);
  EXPECT_MEMEQ(&st, &before, sizeof(st));
}

TEST_CASE(test_r1_parse_info2_roast_counter_be) {
  uint8_t frame[36];
  aillio_r1_info2_t info;
  fixtures_r1_info2_counter(frame);
  EXPECT_EQ(aillio_r1_parse_info2(frame, &info), AILLIO_OK);
  EXPECT_EQ(info.roast_counter, 12345u);
}

TEST_CASE(test_r1_parse_info1) {
  uint8_t frame[32];
  aillio_r1_info1_t info;
  fixtures_r1_info1(frame);
  EXPECT_EQ(aillio_r1_parse_info1(frame, &info), AILLIO_OK);
  EXPECT_EQ(info.serial, 0x1234);
  EXPECT_EQ(info.fw_version, 0x0102);
}

TEST_CASE(test_r1_parse_status2) {
  uint8_t frame[64];
  aillio_r1_status2_t st;
  fixtures_r1_status2(frame);
  EXPECT_EQ(aillio_r1_parse_status2(frame, &st), AILLIO_OK);
  EXPECT_EQ(st.coil_fan2, 1600);
  EXPECT_EQ(st.pht, 220u);
}
