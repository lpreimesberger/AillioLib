#include "test_harness.h"
#include "aillio/r2.h"
#include "crc32_mpeg2.h"
#include "fixtures_r2.h"

static void expect_r2_cmd(const uint8_t *out, const uint8_t payload[4]) {
  uint8_t crc_in[8];
  crc_in[0] = payload[0];
  crc_in[1] = payload[1];
  crc_in[2] = payload[2];
  crc_in[3] = payload[3];
  crc_in[4] = 0;
  crc_in[5] = 0;
  crc_in[6] = 0;
  crc_in[7] = 0;
  uint32_t crc = aillio_crc32_mpeg2(crc_in, 8);
  EXPECT_MEMEQ(out, payload, 4);
  EXPECT_EQ((uint32_t)out[4], crc & 0xFFu);
  EXPECT_EQ((uint32_t)out[5], (crc >> 8) & 0xFFu);
  EXPECT_EQ((uint32_t)out[6], (crc >> 16) & 0xFFu);
  EXPECT_EQ((uint32_t)out[7], (crc >> 24) & 0xFFu);
}

TEST_CASE(test_r2_encode_prs) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_prs(out), AILLIO_OK);
  const uint8_t exp[8] = {0x30, 0x01, 0x00, 0x00, 0xA2, 0x26, 0xFB, 0xD4};
  EXPECT_MEMEQ(out, exp, 8);
}

TEST_CASE(test_r2_encode_fan_plus) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_fan_step(+1, out), AILLIO_OK);
  const uint8_t exp[8] = {0x31, 0x01, 0xAA, 0xAA, 0x5D, 0xF7, 0xC1, 0x70};
  EXPECT_MEMEQ(out, exp, 8);
}

TEST_CASE(test_r2_encode_heater_plus) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_heater_step(+1, out), AILLIO_OK);
  const uint8_t payload[4] = {0x34, 0x01, 0xAA, 0xAA};
  expect_r2_cmd(out, payload);
}

TEST_CASE(test_r2_encode_drum_plus) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_drum_step(+1, out), AILLIO_OK);
  const uint8_t payload[4] = {0x32, 0x01, 0xAA, 0xAA};
  expect_r2_cmd(out, payload);
}

TEST_CASE(test_r2_encode_preheat_200c) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_preheat_c(200, out), AILLIO_OK);
  const uint8_t payload[4] = {0x35, 0x00, 0x00, 0xC8};
  expect_r2_cmd(out, payload);
}

TEST_CASE(test_r2_encode_preheat_out_of_range) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_preheat_c(19, out), AILLIO_ERR_OUT_OF_RANGE);
  EXPECT_EQ(aillio_r2_encode_preheat_c(351, out), AILLIO_ERR_OUT_OF_RANGE);
}

TEST_CASE(test_r2_encode_step_invalid_delta) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_fan_step(0, out), AILLIO_ERR_INVALID_ARG);
  EXPECT_EQ(aillio_r2_encode_fan_step(2, out), AILLIO_ERR_INVALID_ARG);
  EXPECT_EQ(aillio_r2_encode_drum_step(-2, out), AILLIO_ERR_INVALID_ARG);
  EXPECT_EQ(aillio_r2_encode_heater_step(+9, out), AILLIO_ERR_INVALID_ARG);
}

TEST_CASE(test_r2_parse_a0_key_fields) {
  uint8_t frame[64];
  aillio_r2_frame_a0_t a0;
  uint8_t type = 0;
  fixtures_r2_a0_key_fields(frame);
  EXPECT_EQ(aillio_r2_parse_frame(frame, &a0, NULL, NULL, &type), AILLIO_OK);
  EXPECT_EQ(type, 0xA0u);
  EXPECT_NEAR(a0.ibts_bt_c, 200.0f, 1e-5);
  EXPECT_EQ(a0.heater, 5u);
  EXPECT_EQ(a0.fan, 6u);
  EXPECT_EQ(a0.drum, 3u);
  EXPECT_EQ(a0.state, 0x06u);
}

TEST_CASE(test_r2_parse_a1_key_field) {
  uint8_t frame[64];
  aillio_r2_frame_a1_t a1;
  uint8_t type = 0;
  fixtures_r2_a1_key_fields(frame);
  EXPECT_EQ(aillio_r2_parse_frame(frame, NULL, &a1, NULL, &type), AILLIO_OK);
  EXPECT_EQ(type, 0xA1u);
  EXPECT_EQ(a1.drum_rpm, 1234u);
}

TEST_CASE(test_r2_parse_a2_key_field) {
  uint8_t frame[64];
  aillio_r2_frame_a2_t a2;
  uint8_t type = 0;
  fixtures_r2_a2_key_fields(frame);
  EXPECT_EQ(aillio_r2_parse_frame(frame, NULL, NULL, &a2, &type), AILLIO_OK);
  EXPECT_EQ(type, 0xA2u);
  EXPECT_EQ(a2.target_power_w, 2500u);
}

TEST_CASE(test_r2_parse_unknown_type_no_update) {
  uint8_t frame[64];
  uint8_t type = 0xFFu;
  fixtures_r2_unknown_type(frame);
  EXPECT_EQ(aillio_r2_parse_frame(frame, NULL, NULL, NULL, &type),
            AILLIO_OK_NO_UPDATE);
}

TEST_CASE(test_r2_parse_null_args) {
  uint8_t frame[64];
  uint8_t type = 0;
  fixtures_r2_a0_key_fields(frame);
  EXPECT_EQ(aillio_r2_parse_frame(NULL, NULL, NULL, NULL, &type),
            AILLIO_ERR_INVALID_ARG);
  EXPECT_EQ(aillio_r2_parse_frame(frame, NULL, NULL, NULL, NULL),
            AILLIO_ERR_INVALID_ARG);
}