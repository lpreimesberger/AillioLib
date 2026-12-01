#include "aillio/aillio.h"

#include <math.h>
#include <string.h>

static aillio_err_t map_io(int rc) {
  return (rc == 0) ? AILLIO_OK : AILLIO_ERR_IO;
}

static void snap_from_r2_a0(aillio_t *r, const aillio_r2_frame_a0_t *a0) {
  r->snap.model = r->model;
  r->snap.bt_c = a0->ibts_bt_c;
  r->snap.bt_ror = a0->ibts_bt_ror;
  r->snap.probe_c = a0->probe_c;
  r->snap.probe_ror = a0->probe_ror;
  r->snap.heater = a0->heater;
  r->snap.fan = a0->fan;
  r->snap.drum = a0->drum;
  r->snap.roast_min = a0->roast_min;
  r->snap.roast_sec = a0->roast_sec;
  r->snap.state = (aillio_state_t)a0->state;
  r->snap.valid = true;
}

static void snap_from_r1_s1(aillio_t *r, const aillio_r1_status1_t *s1) {
  r->snap.model = r->model;
  r->snap.bt_c = s1->bt;
  r->snap.bt_ror = s1->bt_ror;
  r->snap.probe_c = s1->dt;
  r->snap.probe_ror = NAN;
  r->snap.heater = s1->heater;
  r->snap.fan = s1->fan;
  r->snap.drum = s1->drum;
  r->snap.roast_min = s1->roast_min;
  r->snap.roast_sec = s1->roast_sec;
  r->snap.state = (aillio_state_t)s1->state;
  r->snap.valid = true;
}

static aillio_err_t poll_r2(aillio_t *r) {
  uint8_t frame[AILLIO_FRAME_LEN];
  uint8_t type = 0;
  aillio_err_t err;
  int rc = r->transport.read(r->transport.ctx, frame, AILLIO_FRAME_LEN,
                             AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    return map_io(rc);
  }
  err = aillio_r2_parse_frame(frame, &r->r2_a0, &r->r2_a1, &r->r2_a2, &type);
  if (err == AILLIO_OK_NO_UPDATE) {
    return AILLIO_OK_NO_UPDATE;
  }
  if (err != AILLIO_OK) {
    return err;
  }
  switch (type) {
  case 0xA0u:
    r->r2_a0_valid = true;
    snap_from_r2_a0(r, &r->r2_a0);
    break;
  case 0xA1u:
    r->r2_a1_valid = true;
    break;
  case 0xA2u:
    r->r2_a2_valid = true;
    break;
  default:
    return AILLIO_OK_NO_UPDATE;
  }
  return AILLIO_OK;
}

static aillio_err_t poll_r1(aillio_t *r) {
  uint8_t cmd[4];
  size_t cmd_len = 0;
  uint8_t frame[AILLIO_FRAME_LEN];
  aillio_err_t err;
  aillio_err_t s1_err;
  int rc;

  err = aillio_r1_encode_status1(cmd, &cmd_len);
  if (err != AILLIO_OK) {
    return err;
  }
  rc = r->transport.write(r->transport.ctx, cmd, cmd_len, AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    return map_io(rc);
  }
  rc = r->transport.read(r->transport.ctx, frame, AILLIO_FRAME_LEN,
                         AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    return map_io(rc);
  }
  s1_err = aillio_r1_parse_status1(frame, &r->r1_s1);
  if (s1_err == AILLIO_OK) {
    r->r1_s1_valid = true;
    snap_from_r1_s1(r, &r->r1_s1);
  } else if (s1_err != AILLIO_OK_NO_UPDATE) {
    return s1_err;
  }

  err = aillio_r1_encode_status2(cmd, &cmd_len);
  if (err != AILLIO_OK) {
    return err;
  }
  rc = r->transport.write(r->transport.ctx, cmd, cmd_len, AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    return map_io(rc);
  }
  rc = r->transport.read(r->transport.ctx, frame, AILLIO_FRAME_LEN,
                         AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    return map_io(rc);
  }
  err = aillio_r1_parse_status2(frame, &r->r1_s2);
  if (err != AILLIO_OK) {
    return err;
  }
  r->r1_s2_valid = true;

  if (s1_err == AILLIO_OK_NO_UPDATE) {
    return AILLIO_OK_NO_UPDATE;
  }
  return AILLIO_OK;
}

static void clear_caches(aillio_t *r) {
  memset(&r->snap, 0, sizeof(r->snap));
  r->snap.valid = false;
  memset(&r->r1_s1, 0, sizeof(r->r1_s1));
  memset(&r->r1_s2, 0, sizeof(r->r1_s2));
  memset(&r->r1_i1, 0, sizeof(r->r1_i1));
  memset(&r->r1_i2, 0, sizeof(r->r1_i2));
  memset(&r->r2_a0, 0, sizeof(r->r2_a0));
  memset(&r->r2_a1, 0, sizeof(r->r2_a1));
  memset(&r->r2_a2, 0, sizeof(r->r2_a2));
  r->r1_s1_valid = false;
  r->r1_s2_valid = false;
  r->r2_a0_valid = false;
  r->r2_a1_valid = false;
  r->r2_a2_valid = false;
}

aillio_err_t aillio_init(aillio_t *r, const aillio_transport_t *t, aillio_model_t model) {
  if (r == NULL || t == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (model != AILLIO_MODEL_R1 && model != AILLIO_MODEL_R1_REV3 &&
      model != AILLIO_MODEL_R2) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (t->write == NULL || t->read == NULL || t->delay_ms == NULL ||
      t->now_ms == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }

  memset(r, 0, sizeof(*r));
  r->transport = *t;
  r->model = model;
  r->arm = AILLIO_ARM_NONE;
  r->snap.valid = false;
  /* Sentinels so the first command is never rate-limited at now==0. */
  r->last_step_ms = 0u - AILLIO_STEP_GAP_MS;
  r->last_prs_ms = 0u - AILLIO_PRS_GAP_MS;
  r->last_error = AILLIO_OK;
  return AILLIO_OK;
}

void aillio_shutdown(aillio_t *r) {
  if (r == NULL) {
    return;
  }
  r->arm = AILLIO_ARM_NONE;
  clear_caches(r);
  r->last_step_ms = 0u - AILLIO_STEP_GAP_MS;
  r->last_prs_ms = 0u - AILLIO_PRS_GAP_MS;
  r->last_error = AILLIO_OK;
}

aillio_err_t aillio_arm(aillio_t *r, aillio_arm_t level) {
  if (r == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (level != AILLIO_ARM_NONE && level != AILLIO_ARM_IDENTIFY &&
      level != AILLIO_ARM_READ && level != AILLIO_ARM_CONTROL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  r->arm = level;
  r->last_error = AILLIO_OK;
  return AILLIO_OK;
}

aillio_err_t aillio_snapshot(const aillio_t *r, aillio_snapshot_t *out) {
  if (r == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (r->arm < AILLIO_ARM_READ) {
    return AILLIO_ERR_NOT_ARMED;
  }
  *out = r->snap;
  return AILLIO_OK;
}

aillio_err_t aillio_poll(aillio_t *r) {
  aillio_err_t err;
  if (r == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (r->arm < AILLIO_ARM_READ) {
    r->last_error = AILLIO_ERR_NOT_ARMED;
    return AILLIO_ERR_NOT_ARMED;
  }
  if (r->model == AILLIO_MODEL_R2) {
    err = poll_r2(r);
  } else if (r->model == AILLIO_MODEL_R1 || r->model == AILLIO_MODEL_R1_REV3) {
    err = poll_r1(r);
  } else {
    err = AILLIO_ERR_UNKNOWN_MODEL;
  }
  r->last_error = err;
  return err;
}

static aillio_err_t require_control(aillio_t *r) {
  if (r == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (r->arm < AILLIO_ARM_CONTROL) {
    r->last_error = AILLIO_ERR_NOT_ARMED;
    return AILLIO_ERR_NOT_ARMED;
  }
  return AILLIO_OK;
}

static aillio_err_t require_delta(int delta) {
  if (delta != 1 && delta != -1) {
    return AILLIO_ERR_INVALID_ARG;
  }
  return AILLIO_OK;
}

static bool is_r1(const aillio_t *r) {
  return r->model == AILLIO_MODEL_R1 || r->model == AILLIO_MODEL_R1_REV3;
}

static uint8_t heater_max(const aillio_t *r) {
  return is_r1(r) ? 9u : 14u;
}

static aillio_err_t check_step_pace(aillio_t *r) {
  uint32_t now = r->transport.now_ms(r->transport.ctx);
  if ((now - r->last_step_ms) < AILLIO_STEP_GAP_MS) {
    r->last_error = AILLIO_ERR_RATE_LIMITED;
    return AILLIO_ERR_RATE_LIMITED;
  }
  return AILLIO_OK;
}

static aillio_err_t check_prs_pace(aillio_t *r) {
  uint32_t now = r->transport.now_ms(r->transport.ctx);
  if ((now - r->last_prs_ms) < AILLIO_PRS_GAP_MS) {
    r->last_error = AILLIO_ERR_RATE_LIMITED;
    return AILLIO_ERR_RATE_LIMITED;
  }
  return AILLIO_OK;
}

static aillio_err_t write_cmd(aillio_t *r, const uint8_t *buf, size_t len) {
  int rc = r->transport.write(r->transport.ctx, buf, len, AILLIO_IO_TIMEOUT_MS);
  return map_io(rc);
}

static aillio_err_t send_step_packet(aillio_t *r, const uint8_t *buf, size_t len) {
  aillio_err_t err = write_cmd(r, buf, len);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  r->last_step_ms = r->transport.now_ms(r->transport.ctx);
  r->last_error = AILLIO_OK;
  return AILLIO_OK;
}

aillio_err_t aillio_prs(aillio_t *r) {
  aillio_err_t err;
  uint8_t cmd[AILLIO_FRAME_LEN];
  size_t len = 0;

  err = require_control(r);
  if (err != AILLIO_OK) {
    return err;
  }
  err = check_prs_pace(r);
  if (err != AILLIO_OK) {
    return err;
  }

  if (r->model == AILLIO_MODEL_R2) {
    err = aillio_r2_encode_prs(cmd);
    len = AILLIO_R2_CMD_LEN;
  } else if (is_r1(r)) {
    err = aillio_r1_encode_prs(cmd, &len);
  } else {
    err = AILLIO_ERR_UNKNOWN_MODEL;
  }
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }

  err = write_cmd(r, cmd, len);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  r->last_prs_ms = r->transport.now_ms(r->transport.ctx);
  r->last_error = AILLIO_OK;
  return AILLIO_OK;
}

aillio_err_t aillio_heater_step(aillio_t *r, int delta) {
  aillio_err_t err;
  uint8_t cmd[AILLIO_FRAME_LEN];
  size_t len = 0;
  int next;

  err = require_control(r);
  if (err != AILLIO_OK) {
    return err;
  }
  err = require_delta(delta);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  if (!r->snap.valid) {
    r->last_error = AILLIO_ERR_NO_SETPOINT;
    return AILLIO_ERR_NO_SETPOINT;
  }

  next = (int)r->snap.heater + delta;
  if (next < 0 || next > (int)heater_max(r)) {
    r->last_error = AILLIO_ERR_OUT_OF_RANGE;
    return AILLIO_ERR_OUT_OF_RANGE;
  }

  err = check_step_pace(r);
  if (err != AILLIO_OK) {
    return err;
  }

  if (r->model == AILLIO_MODEL_R2) {
    err = aillio_r2_encode_heater_step(delta, cmd);
    len = AILLIO_R2_CMD_LEN;
  } else if (is_r1(r)) {
    err = aillio_r1_encode_heater_step(delta, cmd, &len);
  } else {
    err = AILLIO_ERR_UNKNOWN_MODEL;
  }
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }

  err = send_step_packet(r, cmd, len);
  if (err != AILLIO_OK) {
    return err;
  }
  r->snap.heater = (uint8_t)next;
  return AILLIO_OK;
}

aillio_err_t aillio_fan_step(aillio_t *r, int delta) {
  aillio_err_t err;
  uint8_t cmd[AILLIO_FRAME_LEN];
  size_t len = 0;
  int next;

  err = require_control(r);
  if (err != AILLIO_OK) {
    return err;
  }
  err = require_delta(delta);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  if (!r->snap.valid) {
    r->last_error = AILLIO_ERR_NO_SETPOINT;
    return AILLIO_ERR_NO_SETPOINT;
  }

  next = (int)r->snap.fan + delta;
  if (next < 1 || next > 12) {
    r->last_error = AILLIO_ERR_OUT_OF_RANGE;
    return AILLIO_ERR_OUT_OF_RANGE;
  }

  err = check_step_pace(r);
  if (err != AILLIO_OK) {
    return err;
  }

  if (r->model == AILLIO_MODEL_R2) {
    err = aillio_r2_encode_fan_step(delta, cmd);
    len = AILLIO_R2_CMD_LEN;
  } else if (is_r1(r)) {
    err = aillio_r1_encode_fan_step(delta, cmd, &len);
  } else {
    err = AILLIO_ERR_UNKNOWN_MODEL;
  }
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }

  err = send_step_packet(r, cmd, len);
  if (err != AILLIO_OK) {
    return err;
  }
  r->snap.fan = (uint8_t)next;
  return AILLIO_OK;
}

aillio_err_t aillio_drum_step(aillio_t *r, int delta) {
  aillio_err_t err;
  uint8_t cmd[AILLIO_FRAME_LEN];
  size_t len = 0;
  int next;

  err = require_control(r);
  if (err != AILLIO_OK) {
    return err;
  }
  err = require_delta(delta);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  if (!r->snap.valid) {
    r->last_error = AILLIO_ERR_NO_SETPOINT;
    return AILLIO_ERR_NO_SETPOINT;
  }

  next = (int)r->snap.drum + delta;
  if (next < 1 || next > 9) {
    r->last_error = AILLIO_ERR_OUT_OF_RANGE;
    return AILLIO_ERR_OUT_OF_RANGE;
  }

  err = check_step_pace(r);
  if (err != AILLIO_OK) {
    return err;
  }

  if (r->model == AILLIO_MODEL_R2) {
    err = aillio_r2_encode_drum_step(delta, cmd);
    len = AILLIO_R2_CMD_LEN;
    if (err != AILLIO_OK) {
      r->last_error = err;
      return err;
    }
    err = send_step_packet(r, cmd, len);
    if (err != AILLIO_OK) {
      return err;
    }
    r->snap.drum = (uint8_t)next;
    return AILLIO_OK;
  }

  if (!is_r1(r)) {
    r->last_error = AILLIO_ERR_UNKNOWN_MODEL;
    return AILLIO_ERR_UNKNOWN_MODEL;
  }

  /* R1: absolute drum_set to snap.drum+delta */
  err = aillio_r1_encode_drum_set((uint8_t)next, cmd, &len);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  err = send_step_packet(r, cmd, len);
  if (err != AILLIO_OK) {
    return err;
  }
  r->snap.drum = (uint8_t)next;
  return AILLIO_OK;
}

static aillio_err_t drum_set_r1(aillio_t *r, uint8_t value) {
  aillio_err_t err;
  uint8_t cmd[AILLIO_FRAME_LEN];
  size_t len = 0;

  if (value < 1u || value > 9u) {
    r->last_error = AILLIO_ERR_OUT_OF_RANGE;
    return AILLIO_ERR_OUT_OF_RANGE;
  }
  err = aillio_r1_encode_drum_set(value, cmd, &len);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  err = write_cmd(r, cmd, len);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  r->snap.drum = value;
  r->last_error = AILLIO_OK;
  return AILLIO_OK;
}

static aillio_err_t drum_set_r2(aillio_t *r, uint8_t value) {
  aillio_err_t err;
  uint8_t cmd[AILLIO_R2_CMD_LEN];
  int delta;
  int first = 1;

  if (!r->snap.valid) {
    r->last_error = AILLIO_ERR_NO_SETPOINT;
    return AILLIO_ERR_NO_SETPOINT;
  }
  if (value < 1u || value > 9u) {
    r->last_error = AILLIO_ERR_OUT_OF_RANGE;
    return AILLIO_ERR_OUT_OF_RANGE;
  }
  if (value == r->snap.drum) {
    r->last_error = AILLIO_OK;
    return AILLIO_OK;
  }

  delta = (value > r->snap.drum) ? 1 : -1;

  while (r->snap.drum != value) {
    if (first) {
      err = check_step_pace(r);
      if (err != AILLIO_OK) {
        return err;
      }
      first = 0;
    } else {
      r->transport.delay_ms(r->transport.ctx, AILLIO_STEP_GAP_MS);
    }

    err = aillio_r2_encode_drum_step(delta, cmd);
    if (err != AILLIO_OK) {
      r->last_error = err;
      return err;
    }
    err = send_step_packet(r, cmd, AILLIO_R2_CMD_LEN);
    if (err != AILLIO_OK) {
      return err;
    }
    r->snap.drum = (uint8_t)((int)r->snap.drum + delta);
  }
  return AILLIO_OK;
}

aillio_err_t aillio_drum_set(aillio_t *r, uint8_t value) {
  aillio_err_t err = require_control(r);
  if (err != AILLIO_OK) {
    return err;
  }
  if (r->model == AILLIO_MODEL_R2) {
    return drum_set_r2(r, value);
  }
  if (is_r1(r)) {
    return drum_set_r1(r, value);
  }
  r->last_error = AILLIO_ERR_UNKNOWN_MODEL;
  return AILLIO_ERR_UNKNOWN_MODEL;
}

aillio_err_t aillio_set_preheat_c(aillio_t *r, uint16_t temp_c) {
  aillio_err_t err;
  uint8_t cmd[AILLIO_R2_CMD_LEN];

  err = require_control(r);
  if (err != AILLIO_OK) {
    return err;
  }
  if (is_r1(r)) {
    r->last_error = AILLIO_ERR_UNSUPPORTED;
    return AILLIO_ERR_UNSUPPORTED;
  }
  if (r->model != AILLIO_MODEL_R2) {
    r->last_error = AILLIO_ERR_UNKNOWN_MODEL;
    return AILLIO_ERR_UNKNOWN_MODEL;
  }

  err = aillio_r2_encode_preheat_c(temp_c, cmd);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  err = write_cmd(r, cmd, AILLIO_R2_CMD_LEN);
  r->last_error = err;
  return err;
}

static bool model_is_r1(const aillio_t *r) {
  return r->model == AILLIO_MODEL_R1 || r->model == AILLIO_MODEL_R1_REV3;
}

aillio_err_t aillio_r2_get_a0(const aillio_t *r, aillio_r2_frame_a0_t *out) {
  if (r == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (r->model != AILLIO_MODEL_R2) {
    return AILLIO_ERR_UNSUPPORTED;
  }
  if (!r->r2_a0_valid) {
    return AILLIO_ERR_NO_SETPOINT;
  }
  *out = r->r2_a0;
  return AILLIO_OK;
}

aillio_err_t aillio_r2_get_a1(const aillio_t *r, aillio_r2_frame_a1_t *out) {
  if (r == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (r->model != AILLIO_MODEL_R2) {
    return AILLIO_ERR_UNSUPPORTED;
  }
  if (!r->r2_a1_valid) {
    return AILLIO_ERR_NO_SETPOINT;
  }
  *out = r->r2_a1;
  return AILLIO_OK;
}

aillio_err_t aillio_r2_get_a2(const aillio_t *r, aillio_r2_frame_a2_t *out) {
  if (r == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (r->model != AILLIO_MODEL_R2) {
    return AILLIO_ERR_UNSUPPORTED;
  }
  if (!r->r2_a2_valid) {
    return AILLIO_ERR_NO_SETPOINT;
  }
  *out = r->r2_a2;
  return AILLIO_OK;
}

aillio_err_t aillio_r1_get_status1(const aillio_t *r, aillio_r1_status1_t *out) {
  if (r == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (!model_is_r1(r)) {
    return AILLIO_ERR_UNSUPPORTED;
  }
  if (!r->r1_s1_valid) {
    return AILLIO_ERR_NO_SETPOINT;
  }
  *out = r->r1_s1;
  return AILLIO_OK;
}

aillio_err_t aillio_r1_get_status2(const aillio_t *r, aillio_r1_status2_t *out) {
  if (r == NULL || out == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (!model_is_r1(r)) {
    return AILLIO_ERR_UNSUPPORTED;
  }
  if (!r->r1_s2_valid) {
    return AILLIO_ERR_NO_SETPOINT;
  }
  *out = r->r1_s2;
  return AILLIO_OK;
}

aillio_err_t aillio_r1_fetch_info(aillio_t *r) {
  uint8_t cmd[4];
  size_t cmd_len = 0;
  uint8_t frame[36];
  aillio_err_t err;
  int rc;

  if (r == NULL) {
    return AILLIO_ERR_INVALID_ARG;
  }
  if (!model_is_r1(r)) {
    r->last_error = AILLIO_ERR_UNSUPPORTED;
    return AILLIO_ERR_UNSUPPORTED;
  }
  if (r->arm < AILLIO_ARM_IDENTIFY) {
    r->last_error = AILLIO_ERR_NOT_ARMED;
    return AILLIO_ERR_NOT_ARMED;
  }

  err = aillio_r1_encode_info1(cmd, &cmd_len);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  rc = r->transport.write(r->transport.ctx, cmd, cmd_len, AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    r->last_error = AILLIO_ERR_IO;
    return AILLIO_ERR_IO;
  }
  rc = r->transport.read(r->transport.ctx, frame, 32u, AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    r->last_error = AILLIO_ERR_IO;
    return AILLIO_ERR_IO;
  }
  err = aillio_r1_parse_info1(frame, &r->r1_i1);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }

  err = aillio_r1_encode_info2(cmd, &cmd_len);
  if (err != AILLIO_OK) {
    r->last_error = err;
    return err;
  }
  rc = r->transport.write(r->transport.ctx, cmd, cmd_len, AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    r->last_error = AILLIO_ERR_IO;
    return AILLIO_ERR_IO;
  }
  rc = r->transport.read(r->transport.ctx, frame, 36u, AILLIO_IO_TIMEOUT_MS);
  if (rc != 0) {
    r->last_error = AILLIO_ERR_IO;
    return AILLIO_ERR_IO;
  }
  err = aillio_r1_parse_info2(frame, &r->r1_i2);
  r->last_error = err;
  return err;
}
