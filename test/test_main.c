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

int main(void) {
  RUN_TEST(test_model_from_vid_pid_r2);
  RUN_TEST(test_crc_mpeg2_123456789);
  RUN_TEST(test_crc_mpeg2_prs_command_input);
  printf("%d tests, %d failures\n", g_tests, g_failures);
  return g_failures ? 1 : 0;
}