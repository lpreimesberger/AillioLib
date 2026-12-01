#include "test_harness.h"
#include "crc32_mpeg2.h"

TEST_CASE(test_crc_mpeg2_123456789) {
  const uint8_t data[] = "123456789";
  EXPECT_EQ(aillio_crc32_mpeg2(data, 9), 0x0376E6E7u);
}

TEST_CASE(test_crc_mpeg2_prs_command_input) {
  const uint8_t in[8] = {0x30, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  EXPECT_EQ(aillio_crc32_mpeg2(in, 8), 0xD4FB26A2u);
}