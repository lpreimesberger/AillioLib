#include "aillio/aillio.h"
#include "mock_transport.h"
#include "test_harness.h"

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
