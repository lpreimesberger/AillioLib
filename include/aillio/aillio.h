#ifndef AILLIO_AILLIO_H
#define AILLIO_AILLIO_H

#include "aillio/types.h"
#include "aillio/transport.h"
#include "aillio/r1.h"
#include "aillio/r2.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Caller-owned session state (no malloc). */
typedef struct aillio {
  aillio_transport_t transport;
  aillio_model_t model;
  aillio_arm_t arm;
  aillio_snapshot_t snap;
  aillio_r1_status1_t r1_s1;
  aillio_r1_status2_t r1_s2;
  aillio_r1_info1_t r1_i1;
  aillio_r1_info2_t r1_i2;
  aillio_r2_frame_a0_t r2_a0;
  aillio_r2_frame_a1_t r2_a1;
  aillio_r2_frame_a2_t r2_a2;
  bool r1_s1_valid, r1_s2_valid, r2_a0_valid, r2_a1_valid, r2_a2_valid;
  uint32_t last_step_ms;
  uint32_t last_prs_ms;
  aillio_err_t last_error;
} aillio_t;

aillio_err_t aillio_init(aillio_t *r, const aillio_transport_t *t, aillio_model_t model);
/* If model==AUTO → AILLIO_ERR_INVALID_ARG (caller must resolve via aillio_model_from_vid_pid) */
void aillio_shutdown(aillio_t *r);
aillio_err_t aillio_arm(aillio_t *r, aillio_arm_t level);
aillio_err_t aillio_snapshot(const aillio_t *r, aillio_snapshot_t *out);
aillio_err_t aillio_poll(aillio_t *r);
/* Requires arm >= READ. Returns AILLIO_OK, AILLIO_OK_NO_UPDATE, or errors. */

aillio_err_t aillio_prs(aillio_t *r);
aillio_err_t aillio_heater_step(aillio_t *r, int delta);
aillio_err_t aillio_fan_step(aillio_t *r, int delta);
aillio_err_t aillio_drum_step(aillio_t *r, int delta); /* R2 native; R1 maps via drum_set ± from snap */
aillio_err_t aillio_drum_set(aillio_t *r, uint8_t value);
aillio_err_t aillio_set_preheat_c(aillio_t *r, uint16_t temp_c); /* R2; R1 → UNSUPPORTED in v1 */

aillio_err_t aillio_r2_get_a0(const aillio_t *r, aillio_r2_frame_a0_t *out);
aillio_err_t aillio_r2_get_a1(const aillio_t *r, aillio_r2_frame_a1_t *out);
aillio_err_t aillio_r2_get_a2(const aillio_t *r, aillio_r2_frame_a2_t *out);
aillio_err_t aillio_r1_get_status1(const aillio_t *r, aillio_r1_status1_t *out);
aillio_err_t aillio_r1_get_status2(const aillio_t *r, aillio_r1_status2_t *out);
aillio_err_t aillio_r1_fetch_info(aillio_t *r); /* ARM_IDENTIFY+; fills r1_i1 / r1_i2 */

#ifdef __cplusplus
}
#endif

#endif
