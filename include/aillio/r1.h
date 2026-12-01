#ifndef AILLIO_R1_H
#define AILLIO_R1_H

#include "aillio/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Info 1 reply — serial / firmware (spec §4.1) */
typedef struct {
  int16_t serial;     /* offsets 0..1 LE */
  int16_t fw_version; /* offsets 24..25 LE */
} aillio_r1_info1_t;

/* Info 2 reply — roast counter (spec §4.2) */
typedef struct {
  uint32_t roast_counter; /* offsets 27..30 BE */
} aillio_r1_info2_t;

/* Status 1 reply — primary telemetry (spec §4.3) */
typedef struct {
  float bt;           /* 0..3  IBTS bean temp °C */
  float bt_ror;       /* 4..7  IBTS BT RoR °C/min */
  float dt;           /* 8..11 bean probe °C */
  float exitt;        /* 16..19 exhaust / exit air °C */
  uint8_t roast_min;  /* 24 */
  uint8_t roast_sec;  /* 25 */
  uint8_t fan;        /* 26 exhaust fan setpoint 1–12 */
  uint8_t heater;     /* 27 induction heater setpoint 0–9 */
  uint8_t drum;       /* 28 drum speed setpoint 1–9 */
  uint8_t state;      /* 29 roaster state machine */
  float irt;          /* 32..35 IR / internal temp 1 °C */
  float pcbt;         /* 36..39 PCB / internal temp 2 °C */
  uint8_t validity;   /* 41 must be 0x0A for a valid frame */
  int16_t fan_rpm;    /* 44..45 exhaust fan tachometer */
  int16_t voltage;    /* 48..49 mains voltage */
  int32_t coil_fan;   /* 52..55 coil cooling fan 1 RPM */
} aillio_r1_status1_t;

/* Status 2 reply — secondary telemetry (spec §4.4) */
typedef struct {
  int32_t coil_fan2; /* 32..35 coil cooling fan 2 RPM */
  uint16_t pht;      /* 40..41 target preheat temperature °C */
} aillio_r1_status2_t;

/* Host→roaster commands: raw 2 or 4 bytes, no CRC. Sets *out_len. */
aillio_err_t aillio_r1_encode_info1(uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_info2(uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_status1(uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_status2(uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_prs(uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_fan_step(int delta, uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_heater_step(int delta, uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_drum_set(uint8_t value, uint8_t *out, size_t *out_len);

aillio_err_t aillio_r1_parse_info1(const uint8_t in[32], aillio_r1_info1_t *out);
aillio_err_t aillio_r1_parse_info2(const uint8_t in[36], aillio_r1_info2_t *out);
aillio_err_t aillio_r1_parse_status1(const uint8_t in[64], aillio_r1_status1_t *out);
/* If in[41] != 0x0A → return AILLIO_OK_NO_UPDATE and leave *out untouched */
aillio_err_t aillio_r1_parse_status2(const uint8_t in[64], aillio_r1_status2_t *out);

#ifdef __cplusplus
}
#endif

#endif
