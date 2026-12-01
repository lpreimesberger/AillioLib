#include "test_harness.h"
#include "aillio/types.h"

TEST_CASE(test_model_from_vid_pid_r2) {
  EXPECT_EQ(aillio_model_from_vid_pid(AILLIO_USB_VID, AILLIO_USB_PID_R2),
            AILLIO_MODEL_R2);
}

int main(void) {
  RUN_TEST(test_model_from_vid_pid_r2);
  printf("%d tests, %d failures\n", g_tests, g_failures);
  return g_failures ? 1 : 0;
}