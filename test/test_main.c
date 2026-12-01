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
  printf("%d tests, %d failures\n", g_tests, g_failures);
  return g_failures ? 1 : 0;
}