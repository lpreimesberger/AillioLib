#include "aillio/aillio.h"

#include <string.h>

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
