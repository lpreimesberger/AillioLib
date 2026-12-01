#ifndef AILLIO_MOCK_TRANSPORT_H
#define AILLIO_MOCK_TRANSPORT_H

#include <stddef.h>
#include <stdint.h>

#include "aillio/transport.h"

typedef struct {
  uint8_t rx[4096];
  size_t rx_len;
  size_t rx_pos;
  uint8_t tx[4096];
  size_t tx_len;
  uint32_t now;
} mock_transport_t;

void mock_init(mock_transport_t *m);
void mock_push_rx(mock_transport_t *m, const uint8_t *b, size_t n);
void mock_clear_tx(mock_transport_t *m);
aillio_transport_t mock_as_transport(mock_transport_t *m);

#endif