#ifndef AILLIO_FIXTURES_R2_H
#define AILLIO_FIXTURES_R2_H

#include <stdint.h>
#include <string.h>

static inline void fixtures_r2_write_u16_le(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)(v & 0xFFu);
  p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static inline void fixtures_r2_write_u32_le(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)(v & 0xFFu);
  p[1] = (uint8_t)((v >> 8) & 0xFFu);
  p[2] = (uint8_t)((v >> 16) & 0xFFu);
  p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static inline void fixtures_r2_write_f32_le(uint8_t *p, float f) {
  uint32_t u;
  memcpy(&u, &f, sizeof(u));
  fixtures_r2_write_u32_le(p, u);
}

/* Synthetic A0: IBTS BT=200.0f, heater=5, fan=6, drum=3, state=ROASTING */
static inline void fixtures_r2_a0_key_fields(uint8_t out[64]) {
  memset(out, 0, 64);
  out[0] = 0xA0u;
  fixtures_r2_write_f32_le(&out[4], 200.0f);
  out[50] = 5u;  /* heater PSet */
  out[51] = 6u;  /* fan FSet */
  out[53] = 3u;  /* drum DSet */
  out[59] = 0x06u; /* ROASTING */
}

/* Synthetic A1: roast drum RPM = 1234 at offset 48..49 */
static inline void fixtures_r2_a1_key_fields(uint8_t out[64]) {
  memset(out, 0, 64);
  out[0] = 0xA1u;
  fixtures_r2_write_u16_le(&out[48], 1234u);
}

/* Synthetic A2: target power setpoint = 2500 W at offset 4..5 */
static inline void fixtures_r2_a2_key_fields(uint8_t out[64]) {
  memset(out, 0, 64);
  out[0] = 0xA2u;
  fixtures_r2_write_u16_le(&out[4], 2500u);
}

static inline void fixtures_r2_unknown_type(uint8_t out[64]) {
  memset(out, 0, 64);
  out[0] = 0xA3u;
}

#endif
