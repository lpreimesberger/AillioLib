#include "aillio/r1.h"

#include <string.h>

static int16_t rd_i16_le(const uint8_t *p) {
  return (int16_t)(uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint16_t rd_u16_le(const uint8_t *p) {
  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static int32_t rd_i32_le(const uint8_t *p) {
  return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                   ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

static uint32_t rd_u32_be(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
         ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static float rd_f32_le(const uint8_t *p) {
  uint32_t u = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
               ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
  float f;
  memcpy(&f, &u, sizeof(f));
  return f;
}

static aillio_err_t encode_bytes(const uint8_t *payload, size_t n, uint8_t *out,
                                 size_t *out_len) {
  if (out == NULL || out_len == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  memcpy(out, payload, n);
  *out_len = n;
  return AILLIO_OK;
}

static aillio_err_t encode_step(uint8_t opcode, int delta, uint8_t *out,
                                size_t *out_len) {
  uint8_t payload[4];
  if (delta != 1 && delta != -1) {
    return AILLIO_ERR_INVALID_ARG;
  }
  payload[0] = opcode;
  payload[1] = (uint8_t)(delta == 1 ? 0x01u : 0x02u);
  payload[2] = 0xAAu;
  payload[3] = 0xAAu;
  return encode_bytes(payload, 4, out, out_len);
}

aillio_err_t aillio_r1_encode_info1(uint8_t *out, size_t *out_len) {
  const uint8_t payload[2] = {0x30u, 0x02u};
  return encode_bytes(payload, 2, out, out_len);
}

aillio_err_t aillio_r1_encode_info2(uint8_t *out, size_t *out_len) {
  const uint8_t payload[2] = {0x89u, 0x01u};
  return encode_bytes(payload, 2, out, out_len);
}

aillio_err_t aillio_r1_encode_status1(uint8_t *out, size_t *out_len) {
  const uint8_t payload[2] = {0x30u, 0x01u};
  return encode_bytes(payload, 2, out, out_len);
}

aillio_err_t aillio_r1_encode_status2(uint8_t *out, size_t *out_len) {
  const uint8_t payload[2] = {0x30u, 0x03u};
  return encode_bytes(payload, 2, out, out_len);
}

aillio_err_t aillio_r1_encode_prs(uint8_t *out, size_t *out_len) {
  const uint8_t payload[4] = {0x30u, 0x01u, 0x00u, 0x00u};
  return encode_bytes(payload, 4, out, out_len);
}

aillio_err_t aillio_r1_encode_fan_step(int delta, uint8_t *out, size_t *out_len) {
  return encode_step(0x31u, delta, out, out_len);
}

aillio_err_t aillio_r1_encode_heater_step(int delta, uint8_t *out,
                                          size_t *out_len) {
  return encode_step(0x34u, delta, out, out_len);
}

aillio_err_t aillio_r1_encode_drum_set(uint8_t value, uint8_t *out,
                                       size_t *out_len) {
  const uint8_t payload[4] = {0x32u, 0x01u, value, 0x00u};
  return encode_bytes(payload, 4, out, out_len);
}

aillio_err_t aillio_r1_parse_info1(const uint8_t in[32], aillio_r1_info1_t *out) {
  if (in == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  out->serial = rd_i16_le(&in[0]);
  out->fw_version = rd_i16_le(&in[24]);
  return AILLIO_OK;
}

aillio_err_t aillio_r1_parse_info2(const uint8_t in[36], aillio_r1_info2_t *out) {
  if (in == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  out->roast_counter = rd_u32_be(&in[27]);
  return AILLIO_OK;
}

aillio_err_t aillio_r1_parse_status1(const uint8_t in[64],
                                     aillio_r1_status1_t *out) {
  if (in == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (in[41] != 0x0Au) {
    return AILLIO_OK_NO_UPDATE;
  }
  out->bt = rd_f32_le(&in[0]);
  out->bt_ror = rd_f32_le(&in[4]);
  out->dt = rd_f32_le(&in[8]);
  out->exitt = rd_f32_le(&in[16]);
  out->roast_min = in[24];
  out->roast_sec = in[25];
  out->fan = in[26];
  out->heater = in[27];
  out->drum = in[28];
  out->state = in[29];
  out->irt = rd_f32_le(&in[32]);
  out->pcbt = rd_f32_le(&in[36]);
  out->validity = in[41];
  out->fan_rpm = rd_i16_le(&in[44]);
  out->voltage = rd_i16_le(&in[48]);
  out->coil_fan = rd_i32_le(&in[52]);
  return AILLIO_OK;
}

aillio_err_t aillio_r1_parse_status2(const uint8_t in[64],
                                     aillio_r1_status2_t *out) {
  if (in == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  out->coil_fan2 = rd_i32_le(&in[32]);
  out->pht = rd_u16_le(&in[40]);
  return AILLIO_OK;
}
