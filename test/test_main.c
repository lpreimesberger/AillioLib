#include "test_harness.h"
#include "aillio/types.h"

int g_failures = 0;
int g_tests = 0;

TEST_CASE(test_model_from_vid_pid_r2) {
  EXPECT_EQ(aillio_model_from_vid_pid(AILLIO_USB_VID, AILLIO_USB_PID_R2),
            AILLIO_MODEL_R2);
}

void test_crc_mpeg2_123456789(void);
void test_crc_mpeg2_prs_command_input(void);
void test_r2_encode_prs(void);
void test_r2_encode_fan_plus(void);
void test_r2_encode_heater_plus(void);
void test_r2_encode_drum_plus(void);
void test_r2_encode_preheat_200c(void);
void test_r2_encode_preheat_out_of_range(void);
void test_r2_encode_step_invalid_delta(void);
void test_r2_parse_a0_key_fields(void);
void test_r2_parse_a1_key_field(void);
void test_r2_parse_a2_key_field(void);
void test_r2_parse_unknown_type_no_update(void);
void test_r2_parse_null_args(void);
void test_r1_encode_info1(void);
void test_r1_encode_info2(void);
void test_r1_encode_status1(void);
void test_r1_encode_status2(void);
void test_r1_encode_prs(void);
void test_r1_encode_fan_plus(void);
void test_r1_encode_fan_minus(void);
void test_r1_encode_heater_plus(void);
void test_r1_encode_heater_minus(void);
void test_r1_encode_drum_set_5(void);
void test_r1_encode_step_invalid_delta(void);
void test_r1_parse_status1_valid(void);
void test_r1_parse_status1_invalid_no_update(void);
void test_r1_parse_info2_roast_counter_be(void);
void test_r1_parse_info1(void);
void test_r1_parse_status2(void);
void test_mock_transport_write_read_roundtrip(void);
void test_init_rejects_auto(void);
void test_arm_levels(void);
void test_snapshot_requires_read_arm(void);
void test_poll_requires_read_arm(void);
void test_poll_r2_a0_updates_snapshot(void);
void test_poll_r2_unknown_frame_no_update(void);
void test_poll_r1_status_pair_updates_snapshot(void);
void test_poll_r1_invalid_status1_retains_snap(void);
void test_control_requires_arm(void);
void test_heater_step_rate_limited(void);
void test_heater_step_out_of_range(void);
void test_r2_drum_set_synthesizes_steps(void);
void test_r1_drum_set_absolute(void);

int main(void) {
  RUN_TEST(test_model_from_vid_pid_r2);
  RUN_TEST(test_crc_mpeg2_123456789);
  RUN_TEST(test_crc_mpeg2_prs_command_input);
  RUN_TEST(test_r2_encode_prs);
  RUN_TEST(test_r2_encode_fan_plus);
  RUN_TEST(test_r2_encode_heater_plus);
  RUN_TEST(test_r2_encode_drum_plus);
  RUN_TEST(test_r2_encode_preheat_200c);
  RUN_TEST(test_r2_encode_preheat_out_of_range);
  RUN_TEST(test_r2_encode_step_invalid_delta);
  RUN_TEST(test_r2_parse_a0_key_fields);
  RUN_TEST(test_r2_parse_a1_key_field);
  RUN_TEST(test_r2_parse_a2_key_field);
  RUN_TEST(test_r2_parse_unknown_type_no_update);
  RUN_TEST(test_r2_parse_null_args);
  RUN_TEST(test_r1_encode_info1);
  RUN_TEST(test_r1_encode_info2);
  RUN_TEST(test_r1_encode_status1);
  RUN_TEST(test_r1_encode_status2);
  RUN_TEST(test_r1_encode_prs);
  RUN_TEST(test_r1_encode_fan_plus);
  RUN_TEST(test_r1_encode_fan_minus);
  RUN_TEST(test_r1_encode_heater_plus);
  RUN_TEST(test_r1_encode_heater_minus);
  RUN_TEST(test_r1_encode_drum_set_5);
  RUN_TEST(test_r1_encode_step_invalid_delta);
  RUN_TEST(test_r1_parse_status1_valid);
  RUN_TEST(test_r1_parse_status1_invalid_no_update);
  RUN_TEST(test_r1_parse_info2_roast_counter_be);
  RUN_TEST(test_r1_parse_info1);
  RUN_TEST(test_r1_parse_status2);
  RUN_TEST(test_mock_transport_write_read_roundtrip);
  RUN_TEST(test_init_rejects_auto);
  RUN_TEST(test_arm_levels);
  RUN_TEST(test_snapshot_requires_read_arm);
  RUN_TEST(test_poll_requires_read_arm);
  RUN_TEST(test_poll_r2_a0_updates_snapshot);
  RUN_TEST(test_poll_r2_unknown_frame_no_update);
  RUN_TEST(test_poll_r1_status_pair_updates_snapshot);
  RUN_TEST(test_poll_r1_invalid_status1_retains_snap);
  RUN_TEST(test_control_requires_arm);
  RUN_TEST(test_heater_step_rate_limited);
  RUN_TEST(test_heater_step_out_of_range);
  RUN_TEST(test_r2_drum_set_synthesizes_steps);
  RUN_TEST(test_r1_drum_set_absolute);
  printf("%d tests, %d failures\n", g_tests, g_failures);
  return g_failures ? 1 : 0;
}
