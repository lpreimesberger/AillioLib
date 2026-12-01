#ifndef AILLIO_TRANSPORT_H
#define AILLIO_TRANSPORT_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  void *ctx;
  int (*write)(void *ctx, const uint8_t *buf, size_t len, uint32_t timeout_ms);
  int (*read)(void *ctx, uint8_t *buf, size_t len, uint32_t timeout_ms);
  void (*delay_ms)(void *ctx, uint32_t ms);
  uint32_t (*now_ms)(void *ctx);
} aillio_transport_t;
/* write/read return 0 on success, negative on error; short I/O is an error */

#ifdef __cplusplus
}
#endif
#endif
