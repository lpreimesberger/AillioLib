#include "aillio/r2.h"
#include "crc32_mpeg2.h"

#include <stdint.h>

static aillio_err_t aillio_r2_encode_payload(const uint8_t payload[4],
                                           uint8_t out[AILLIO_R2_CMD_LEN]) {
  uint8_t crc_in[8];
  crc_in[0] = payload[0];
  crc_in[1] = payload[1];
  crc_in[2] = payload[2];
  crc_in[3] = payload[3];
  crc_in[4] = 0;
  crc_in[5] = 0;
  crc_in[6] = 0;
  crc_in[7] = 0;
  uint32_t crc = aillio_crc32_mpeg2(crc_in, 8);
  out[0] = payload[0];
  out[1] = payload[1];
  out[2] = payload[2];
  out[3] = payload[3];
  out[4] = (uint8_t)(crc & 0xFFu);
  out[5] = (uint8_t)((crc >> 8) & 0xFFu);
  out[6] = (uint8_t)((crc >> 16) & 0xFFu);
  out[7] = (uint8_t)((crc >> 24) & 0xFFu);
  return AILLIO_OK;
}

static aillio_err_t aillio_r2_encode_step(uint8_t opcode, int delta,
                                          uint8_t out[AILLIO_R2_CMD_LEN]) {
  if (delta != 1 && delta != -1) {
    return AILLIO_ERR_INVALID_ARG;
  }
  const uint8_t payload[4] = {opcode, (uint8_t)(delta == 1 ? 0x01u : 0x02u),
                              0xAAu, 0xAAu};
  return aillio_r2_encode_payload(payload, out);
}

aillio_err_t aillio_r2_encode_prs(uint8_t out[AILLIO_R2_CMD_LEN]) {
  const uint8_t payload[4] = {0x30u, 0x01u, 0x00u, 0x00u};
  return aillio_r2_encode_payload(payload, out);
}

aillio_err_t aillio_r2_encode_fan_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]) {
  return aillio_r2_encode_step(0x31u, delta, out);
}

aillio_err_t aillio_r2_encode_drum_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]) {
  return aillio_r2_encode_step(0x32u, delta, out);
}

aillio_err_t aillio_r2_encode_heater_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]) {
  return aillio_r2_encode_step(0x34u, delta, out);
}

aillio_err_t aillio_r2_encode_preheat_c(uint16_t temp_c, uint8_t out[AILLIO_R2_CMD_LEN]) {
  if (temp_c < 20u || temp_c > 350u) {
    return AILLIO_ERR_OUT_OF_RANGE;
  }
  const uint8_t payload[4] = {0x35u, 0x00u, (uint8_t)(temp_c >> 8),
                              (uint8_t)(temp_c & 0xFFu)};
  return aillio_r2_encode_payload(payload, out);
}