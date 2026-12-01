#ifndef AILLIO_R2_H
#define AILLIO_R2_H

#include "aillio/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Frame 0xA0 — Temperatures, Setpoints & State (spec §3.1) */
typedef struct {
  uint8_t frame_type;
  uint8_t reserved_header[3];
  float ibts_bt_c;
  float ibts_bt_ror;
  float ibts_ambient_c;
  float probe_c;
  float probe_ror;
  float energy;
  float diff_air_pressure_pa;
  uint16_t exhaust_fan_rpm;
  uint16_t inlet_air_c_x10;
  uint16_t hot_air_c_x10;
  uint16_t exhaust_air_c_x10;
  uint16_t abs_pressure_hpa_x10;
  uint16_t humidity_pct_x10;
  uint16_t humidity_sensor_c_x10;
  uint8_t roast_min;
  uint8_t crack_mark_flag;
  uint8_t roast_sec;
  uint8_t reserved_49;
  uint8_t heater;   /* PSet 0–14 */
  uint8_t fan;      /* FSet 1–12 */
  uint8_t ha_set;   /* HASet */
  uint8_t drum;     /* DSet 1–9 */
  uint8_t r_count;
  uint8_t fc_sample_index;
  uint8_t fc_detected_count;
  uint8_t roasting_mode;
  uint8_t status_flags;
  uint8_t state;
  uint8_t trailing[4];
} aillio_r2_frame_a0_t;

/* Frame 0xA1 — Fans, Drum Tachometer & Diagnostics (spec §3.2) */
typedef struct {
  uint8_t frame_type;
  uint8_t reserved_header[3];
  uint8_t active_error_count;
  uint8_t aux_diag[3]; /* u8_1, u8_2, u8_3 */
  uint8_t error_slot1[4]; /* Category, Type, Info, Value */
  uint8_t error_slot2[4];
  uint16_t coil_fan1_duty;
  uint16_t coil_fan2_duty;
  uint16_t induction_fan1_duty;
  uint16_t induction_fan2_duty;
  uint16_t induction_blower_duty;
  uint16_t icf1_fan_duty;
  uint16_t exhaust_blower_duty;
  uint16_t vibrator_motor_duty;
  uint16_t reserved_u16_1;
  uint16_t coil_fan1_rpm;
  uint16_t coil_fan2_rpm;
  uint16_t induction_fan1_rpm;
  uint16_t induction_fan2_rpm;
  uint16_t induction_blower_rpm;
  uint16_t icf1_fan_rpm;
  uint16_t ibts_cooling_fan_rpm;
  uint16_t drum_rpm;
  uint16_t reserved_u16_3;
  uint16_t control_board_fault_flags;
  uint8_t reserved_54_57[4];
  uint16_t front_panel_buttons;
  uint8_t trailing[4];
} aillio_r2_frame_a1_t;

/* Frame 0xA2 — Induction Power & Electrical Telemetry (spec §3.3) */
typedef struct {
  uint8_t frame_type;
  uint8_t reserved_header[3];
  uint16_t target_power_w;
  uint16_t mains_freq_hz_x100;
  uint16_t igbt_switching_freq_hz;
  uint16_t igbt_fault_register;
  uint16_t igbt_temp1_c_x10;
  uint16_t igbt_temp2_c_x10;
  uint16_t elapsed_state_sec;
  uint16_t power_board_status;
  uint16_t power_board_error;
  uint16_t active_power_w_x10;
  uint16_t reactive_power_var_x10;
  uint16_t apparent_power_va_x10;
  uint16_t mains_voltage_v_x10;
  uint16_t mains_current_a_x1000;
  uint16_t energy_wh;
  uint16_t aux_u16[4]; /* u16_1 .. u16_4 */
  uint8_t aux_u8[2];   /* u8_5, u8_6 */
  uint32_t aux_u32_7;
  float aux_f32[3]; /* f32_8, f32_9, f32_10 */
  uint8_t trailing[4];
} aillio_r2_frame_a2_t;

aillio_err_t aillio_r2_encode_prs(uint8_t out[AILLIO_R2_CMD_LEN]);
aillio_err_t aillio_r2_encode_fan_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]);
aillio_err_t aillio_r2_encode_drum_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]);
aillio_err_t aillio_r2_encode_heater_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]);
aillio_err_t aillio_r2_encode_preheat_c(uint16_t temp_c, uint8_t out[AILLIO_R2_CMD_LEN]);
/* delta must be +1 or -1; else AILLIO_ERR_INVALID_ARG */

aillio_err_t aillio_r2_parse_frame(const uint8_t in[64],
                                   aillio_r2_frame_a0_t *a0,
                                   aillio_r2_frame_a1_t *a1,
                                   aillio_r2_frame_a2_t *a2,
                                   uint8_t *out_type);

#ifdef __cplusplus
}
#endif

#endif
