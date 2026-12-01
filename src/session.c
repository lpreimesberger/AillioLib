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
  if (model == AILLIO_MODEL_AUTO) {
    return AILLIO_ERR_INVALID_ARG;
  }

  memset(r, 0, sizeof(*r));
  r->transport = *t;
  r->model = model;
  r->arm = AILLIO_ARM_NONE;
  r->snap.valid = false;
  r->last_error = AILLIO_OK;
  return AILLIO_OK;
}

void aillio_shutdown(aillio_t *r) {
  if (r == NULL) {
    return;
  }
  r->arm = AILLIO_ARM_NONE;
  clear_caches(r);
  r->last_step_ms = 0;
  r->last_prs_ms = 0;
  r->last_error = AILLIO_OK;
}

aillio_err_t aillio_arm(aillio_t *r, aillio_arm_t level) {
  if (r == NULL) {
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
