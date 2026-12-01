#ifndef AILLIO_TYPES_H
#define AILLIO_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AILLIO_USB_VID           0x0483u
#define AILLIO_USB_PID_R1        0x5741u
#define AILLIO_USB_PID_R1_REV3   0xA27Eu
#define AILLIO_USB_PID_R2        0xA4CDu
/* USB topology hints for host apps (library does not perform USB I/O) */
#define AILLIO_USB_CONFIG        1u
#define AILLIO_USB_INTERFACE     1u
#define AILLIO_USB_ALT_SETTING   0u
#define AILLIO_R1_EP_OUT         0x03u
#define AILLIO_R1_EP_IN          0x81u
/* R2 endpoints are bulk/interrupt on interface 1; exact addresses are host-discovered.
   Publish the same config/interface constants; apps query descriptors for EP addresses. */
#define AILLIO_IO_TIMEOUT_MS     1000u
#define AILLIO_STEP_GAP_MS       100u
#define AILLIO_PRS_GAP_MS        500u
#define AILLIO_FRAME_LEN         64u
#define AILLIO_R2_CMD_LEN        8u

typedef enum {
  AILLIO_MODEL_UNKNOWN = 0,
  AILLIO_MODEL_R1,
  AILLIO_MODEL_R1_REV3,
  AILLIO_MODEL_R2,
  AILLIO_MODEL_AUTO
} aillio_model_t;

typedef enum {
  AILLIO_ARM_NONE = 0,
  AILLIO_ARM_IDENTIFY = 1,
  AILLIO_ARM_READ = 2,
  AILLIO_ARM_CONTROL = 3
} aillio_arm_t;
/* CONTROL includes READ includes IDENTIFY */

typedef enum {
  AILLIO_OK = 0,
  AILLIO_OK_NO_UPDATE = 1, /* soft success: poll discarded idle/unknown frame */
  AILLIO_ERR_INVALID_ARG = -1,
  AILLIO_ERR_NOT_ARMED = -2,
  AILLIO_ERR_RATE_LIMITED = -3,
  AILLIO_ERR_OUT_OF_RANGE = -4,
  AILLIO_ERR_UNSUPPORTED = -5,
  AILLIO_ERR_TIMEOUT = -6,
  AILLIO_ERR_IO = -7,
  AILLIO_ERR_BAD_FRAME = -8,
  AILLIO_ERR_CRC = -9,
  AILLIO_ERR_NO_SETPOINT = -10,
  AILLIO_ERR_UNKNOWN_MODEL = -11
} aillio_err_t;

typedef enum {
  AILLIO_STATE_OFF = 0x00,
  AILLIO_STATE_PREHEATING = 0x02,
  AILLIO_STATE_STABILIZING = 0x03, /* R2 */
  AILLIO_STATE_CHARGE = 0x04,
  AILLIO_STATE_ROASTING = 0x06,
  AILLIO_STATE_COOLDOWN = 0x07,   /* R2 */
  AILLIO_STATE_COOLING = 0x08,
  AILLIO_STATE_SHUTDOWN = 0x09,
  AILLIO_STATE_POWER_ON_RESET = 0x0B /* R2 */
} aillio_state_t;

typedef struct {
  aillio_model_t model;
  float bt_c;
  float bt_ror;
  float probe_c;      /* NaN if unavailable */
  float probe_ror;    /* NaN if unavailable */
  uint8_t heater;
  uint8_t fan;
  uint8_t drum;
  uint8_t roast_min;
  uint8_t roast_sec;
  aillio_state_t state;
  bool valid;
} aillio_snapshot_t;

aillio_model_t aillio_model_from_vid_pid(uint16_t vid, uint16_t pid);

#ifdef __cplusplus
}
#endif
#endif
