#include "aillio/r2.h"
#include "crc32_mpeg2.h"

#include <stdint.h>
#include <string.h>

static uint16_t rd_u16_le(const uint8_t *p) {
  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t rd_u32_le(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
         ((uint32_t)p[3] << 24);
}

static float rd_f32_le(const uint8_t *p) {
  uint32_t u = rd_u32_le(p);
  float f;
  memcpy(&f, &u, sizeof(f));
  return f;
}

static void parse_a0(const uint8_t in[64], aillio_r2_frame_a0_t *a0) {
  a0->frame_type = in[0];
  a0->reserved_header[0] = in[1];
  a0->reserved_header[1] = in[2];
  a0->reserved_header[2] = in[3];
  a0->ibts_bt_c = rd_f32_le(&in[4]);
  a0->ibts_bt_ror = rd_f32_le(&in[8]);
  a0->ibts_ambient_c = rd_f32_le(&in[12]);
  a0->probe_c = rd_f32_le(&in[16]);
  a0->probe_ror = rd_f32_le(&in[20]);
  a0->energy = rd_f32_le(&in[24]);
  a0->diff_air_pressure_pa = rd_f32_le(&in[28]);
  a0->exhaust_fan_rpm = rd_u16_le(&in[32]);
  a0->inlet_air_c_x10 = rd_u16_le(&in[34]);
  a0->hot_air_c_x10 = rd_u16_le(&in[36]);
  a0->exhaust_air_c_x10 = rd_u16_le(&in[38]);
  a0->abs_pressure_hpa_x10 = rd_u16_le(&in[40]);
  a0->humidity_pct_x10 = rd_u16_le(&in[42]);
  a0->humidity_sensor_c_x10 = rd_u16_le(&in[44]);
  a0->roast_min = in[46];
  a0->crack_mark_flag = in[47];
  a0->roast_sec = in[48];
  a0->reserved_49 = in[49];
  a0->heater = in[50];
  a0->fan = in[51];
  a0->ha_set = in[52];
  a0->drum = in[53];
  a0->r_count = in[54];
  a0->fc_sample_index = in[55];
  a0->fc_detected_count = in[56];
  a0->roasting_mode = in[57];
  a0->status_flags = in[58];
  a0->state = in[59];
  a0->trailing[0] = in[60];
  a0->trailing[1] = in[61];
  a0->trailing[2] = in[62];
  a0->trailing[3] = in[63];
}

static void parse_a1(const uint8_t in[64], aillio_r2_frame_a1_t *a1) {
  a1->frame_type = in[0];
  a1->reserved_header[0] = in[1];
  a1->reserved_header[1] = in[2];
  a1->reserved_header[2] = in[3];
  a1->active_error_count = in[4];
  a1->aux_diag[0] = in[5];
  a1->aux_diag[1] = in[6];
  a1->aux_diag[2] = in[7];
  memcpy(a1->error_slot1, &in[8], 4);
  memcpy(a1->error_slot2, &in[12], 4);
  a1->coil_fan1_duty = rd_u16_le(&in[16]);
  a1->coil_fan2_duty = rd_u16_le(&in[18]);
  a1->induction_fan1_duty = rd_u16_le(&in[20]);
  a1->induction_fan2_duty = rd_u16_le(&in[22]);
  a1->induction_blower_duty = rd_u16_le(&in[24]);
  a1->icf1_fan_duty = rd_u16_le(&in[26]);
  a1->exhaust_blower_duty = rd_u16_le(&in[28]);
  a1->vibrator_motor_duty = rd_u16_le(&in[30]);
  a1->reserved_u16_1 = rd_u16_le(&in[32]);
  a1->coil_fan1_rpm = rd_u16_le(&in[34]);
  a1->coil_fan2_rpm = rd_u16_le(&in[36]);
  a1->induction_fan1_rpm = rd_u16_le(&in[38]);
  a1->induction_fan2_rpm = rd_u16_le(&in[40]);
  a1->induction_blower_rpm = rd_u16_le(&in[42]);
  a1->icf1_fan_rpm = rd_u16_le(&in[44]);
  a1->ibts_cooling_fan_rpm = rd_u16_le(&in[46]);
  a1->drum_rpm = rd_u16_le(&in[48]);
  a1->reserved_u16_3 = rd_u16_le(&in[50]);
  a1->control_board_fault_flags = rd_u16_le(&in[52]);
  memcpy(a1->reserved_54_57, &in[54], 4);
  a1->front_panel_buttons = rd_u16_le(&in[58]);
  a1->trailing[0] = in[60];
  a1->trailing[1] = in[61];
  a1->trailing[2] = in[62];
  a1->trailing[3] = in[63];
}

static void parse_a2(const uint8_t in[64], aillio_r2_frame_a2_t *a2) {
  a2->frame_type = in[0];
  a2->reserved_header[0] = in[1];
  a2->reserved_header[1] = in[2];
  a2->reserved_header[2] = in[3];
  a2->target_power_w = rd_u16_le(&in[4]);
  a2->mains_freq_hz_x100 = rd_u16_le(&in[6]);
  a2->igbt_switching_freq_hz = rd_u16_le(&in[8]);
  a2->igbt_fault_register = rd_u16_le(&in[10]);
  a2->igbt_temp1_c_x10 = rd_u16_le(&in[12]);
  a2->igbt_temp2_c_x10 = rd_u16_le(&in[14]);
  a2->elapsed_state_sec = rd_u16_le(&in[16]);
  a2->power_board_status = rd_u16_le(&in[18]);
  a2->power_board_error = rd_u16_le(&in[20]);
  a2->active_power_w_x10 = rd_u16_le(&in[22]);
  a2->reactive_power_var_x10 = rd_u16_le(&in[24]);
  a2->apparent_power_va_x10 = rd_u16_le(&in[26]);
  a2->mains_voltage_v_x10 = rd_u16_le(&in[28]);
  a2->mains_current_a_x1000 = rd_u16_le(&in[30]);
  a2->energy_wh = rd_u16_le(&in[32]);
  a2->aux_u16[0] = rd_u16_le(&in[34]);
  a2->aux_u16[1] = rd_u16_le(&in[36]);
  a2->aux_u16[2] = rd_u16_le(&in[38]);
  a2->aux_u16[3] = rd_u16_le(&in[40]);
  a2->aux_u8[0] = in[42];
  a2->aux_u8[1] = in[43];
  a2->aux_u32_7 = rd_u32_le(&in[44]);
  a2->aux_f32[0] = rd_f32_le(&in[48]);
  a2->aux_f32[1] = rd_f32_le(&in[52]);
  a2->aux_f32[2] = rd_f32_le(&in[56]);
  a2->trailing[0] = in[60];
  a2->trailing[1] = in[61];
  a2->trailing[2] = in[62];
  a2->trailing[3] = in[63];
}

aillio_err_t aillio_r2_parse_frame(const uint8_t in[64],
                                   aillio_r2_frame_a0_t *a0,
                                   aillio_r2_frame_a1_t *a1,
                                   aillio_r2_frame_a2_t *a2,
                                   uint8_t *out_type) {
  if (in == NULL || out_type == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  switch (in[0]) {
  case 0xA0u:
    if (a0 != NULL) {
      parse_a0(in, a0);
    }
    *out_type = 0xA0u;
    return AILLIO_OK;
  case 0xA1u:
    if (a1 != NULL) {
      parse_a1(in, a1);
    }
    *out_type = 0xA1u;
    return AILLIO_OK;
  case 0xA2u:
    if (a2 != NULL) {
      parse_a2(in, a2);
    }
    *out_type = 0xA2u;
    return AILLIO_OK;
  default:
    return AILLIO_OK_NO_UPDATE;
  }
}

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