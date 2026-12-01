#ifndef AILLIO_FIXTURES_R1_H
#define AILLIO_FIXTURES_R1_H

#include <stdint.h>
#include <string.h>

static inline void fixtures_r1_write_u16_le(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)(v & 0xFFu);
  p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static inline void fixtures_r1_write_i16_le(uint8_t *p, int16_t v) {
  fixtures_r1_write_u16_le(p, (uint16_t)v);
}

static inline void fixtures_r1_write_u32_le(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)(v & 0xFFu);
  p[1] = (uint8_t)((v >> 8) & 0xFFu);
  p[2] = (uint8_t)((v >> 16) & 0xFFu);
  p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static inline void fixtures_r1_write_i32_le(uint8_t *p, int32_t v) {
  fixtures_r1_write_u32_le(p, (uint32_t)v);
}

static inline void fixtures_r1_write_u32_be(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)((v >> 24) & 0xFFu);
  p[1] = (uint8_t)((v >> 16) & 0xFFu);
  p[2] = (uint8_t)((v >> 8) & 0xFFu);
  p[3] = (uint8_t)(v & 0xFFu);
}

static inline void fixtures_r1_write_f32_le(uint8_t *p, float f) {
  uint32_t u;
  memcpy(&u, &f, sizeof(u));
  fixtures_r1_write_u32_le(p, u);
}

/* Valid Status1: BT=200, setpoints fan=6 heater=5 drum=3, state=ROASTING, byte41=0x0A */
static inline void fixtures_r1_status1_valid(uint8_t out[64]) {
  memset(out, 0, 64);
  fixtures_r1_write_f32_le(&out[0], 200.0f);
  fixtures_r1_write_f32_le(&out[4], 12.5f);
  fixtures_r1_write_f32_le(&out[8], 195.0f);
  fixtures_r1_write_f32_le(&out[16], 180.0f);
  out[24] = 5u;
  out[25] = 30u;
  out[26] = 6u;
  out[27] = 5u;
  out[28] = 3u;
  out[29] = 0x06u;
  fixtures_r1_write_f32_le(&out[32], 90.0f);
  fixtures_r1_write_f32_le(&out[36], 45.0f);
  out[41] = 0x0Au;
  fixtures_r1_write_i16_le(&out[44], 2400);
  fixtures_r1_write_i16_le(&out[48], 230);
  fixtures_r1_write_i32_le(&out[52], 1500);
}

/* Idle alternate: byte 41 != 0x0A */
static inline void fixtures_r1_status1_invalid(uint8_t out[64]) {
  fixtures_r1_status1_valid(out);
  out[41] = 0x00u;
}

/* Info2 with roast counter 12345 at offsets 27..30 big-endian */
static inline void fixtures_r1_info2_counter(uint8_t out[36]) {
  memset(out, 0, 36);
  fixtures_r1_write_u32_be(&out[27], 12345u);
}

/* Info1 serial=0x1234, fw=0x0102 */
static inline void fixtures_r1_info1(uint8_t out[32]) {
  memset(out, 0, 32);
  fixtures_r1_write_i16_le(&out[0], 0x1234);
  fixtures_r1_write_i16_le(&out[24], 0x0102);
}

/* Status2: coil_fan2=1600, pht=220 */
static inline void fixtures_r1_status2(uint8_t out[64]) {
  memset(out, 0, 64);
  fixtures_r1_write_i32_le(&out[32], 1600);
  fixtures_r1_write_u16_le(&out[40], 220u);
}

#endif
