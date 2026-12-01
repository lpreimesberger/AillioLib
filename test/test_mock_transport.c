#include "test_harness.h"
#include "mock_transport.h"

TEST_CASE(test_mock_transport_write_read_roundtrip) {
  mock_transport_t m;
  const uint8_t payload[] = {0x10, 0x20, 0x30, 0x40};
  uint8_t got[sizeof(payload)];

  mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);

  EXPECT_EQ(t.write(t.ctx, payload, sizeof(payload), 1000), 0);
  EXPECT_EQ((int)m.tx_len, (int)sizeof(payload));
  EXPECT_MEMEQ(m.tx, payload, sizeof(payload));

  mock_push_rx(&m, payload, sizeof(payload));
  EXPECT_EQ(t.read(t.ctx, got, sizeof(got), 1000), 0);
  EXPECT_MEMEQ(got, payload, sizeof(got));

  EXPECT_EQ(t.read(t.ctx, got, 1, 1000), -1);

  EXPECT_EQ(t.now_ms(t.ctx), 0u);
  t.delay_ms(t.ctx, 250);
  EXPECT_EQ(t.now_ms(t.ctx), 250u);

  mock_clear_tx(&m);
  EXPECT_EQ((int)m.tx_len, 0);
}