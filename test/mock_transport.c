#include "mock_transport.h"

#include <string.h>

void mock_init(mock_transport_t *m)
{
  memset(m, 0, sizeof(*m));
}

void mock_push_rx(mock_transport_t *m, const uint8_t *b, size_t n)
{
  if (n == 0 || m->rx_len + n > sizeof(m->rx)) {
    return;
  }
  memcpy(m->rx + m->rx_len, b, n);
  m->rx_len += n;
}

void mock_clear_tx(mock_transport_t *m)
{
  m->tx_len = 0;
}

static int mock_write(void *ctx, const uint8_t *buf, size_t len, uint32_t timeout_ms)
{
  mock_transport_t *m = ctx;
  (void)timeout_ms;
  if (len == 0 || m->tx_len + len > sizeof(m->tx)) {
    return -1;
  }
  memcpy(m->tx + m->tx_len, buf, len);
  m->tx_len += len;
  return 0;
}

static int mock_read(void *ctx, uint8_t *buf, size_t len, uint32_t timeout_ms)
{
  mock_transport_t *m = ctx;
  (void)timeout_ms;
  if (len == 0) {
    return -1;
  }
  if (m->rx_pos + len > m->rx_len) {
    return -1;
  }
  memcpy(buf, m->rx + m->rx_pos, len);
  m->rx_pos += len;
  return 0;
}

static void mock_delay_ms(void *ctx, uint32_t ms)
{
  mock_transport_t *m = ctx;
  m->now += ms;
}

static uint32_t mock_now_ms(void *ctx)
{
  const mock_transport_t *m = ctx;
  return m->now;
}

aillio_transport_t mock_as_transport(mock_transport_t *m)
{
  aillio_transport_t t;

  t.ctx = m;
  t.write = mock_write;
  t.read = mock_read;
  t.delay_ms = mock_delay_ms;
  t.now_ms = mock_now_ms;
  return t;
}