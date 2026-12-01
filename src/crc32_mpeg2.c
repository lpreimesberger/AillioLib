#include "crc32_mpeg2.h"

#define AILLIO_CRC32_MPEG2_POLY 0x04C11DB7u
#define AILLIO_CRC32_MPEG2_INIT  0xFFFFFFFFu

uint32_t aillio_crc32_mpeg2(const uint8_t *data, size_t len) {
  uint32_t crc = AILLIO_CRC32_MPEG2_INIT;
  size_t i;
  int bit;

  for (i = 0; i < len; i++) {
    crc ^= (uint32_t)data[i] << 24;
    for (bit = 0; bit < 8; bit++) {
      if (crc & 0x80000000u) {
        crc = (crc << 1) ^ AILLIO_CRC32_MPEG2_POLY;
      } else {
        crc <<= 1;
      }
    }
  }

  return crc;
}