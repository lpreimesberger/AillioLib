#include "aillio/types.h"

aillio_model_t aillio_model_from_vid_pid(uint16_t vid, uint16_t pid) {
  if (vid != AILLIO_USB_VID) {
    return AILLIO_MODEL_UNKNOWN;
  }
  if (pid == AILLIO_USB_PID_R2) {
    return AILLIO_MODEL_R2;
  }
  if (pid == AILLIO_USB_PID_R1) {
    return AILLIO_MODEL_R1;
  }
  if (pid == AILLIO_USB_PID_R1_REV3) {
    return AILLIO_MODEL_R1_REV3;
  }
  return AILLIO_MODEL_UNKNOWN;
}
