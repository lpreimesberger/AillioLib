#ifndef AILLIO_R2_H
#define AILLIO_R2_H

#include "aillio/types.h"

#ifdef __cplusplus
extern "C" {
#endif

aillio_err_t aillio_r2_encode_prs(uint8_t out[AILLIO_R2_CMD_LEN]);
aillio_err_t aillio_r2_encode_fan_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]);
aillio_err_t aillio_r2_encode_drum_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]);
aillio_err_t aillio_r2_encode_heater_step(int delta, uint8_t out[AILLIO_R2_CMD_LEN]);
aillio_err_t aillio_r2_encode_preheat_c(uint16_t temp_c, uint8_t out[AILLIO_R2_CMD_LEN]);
/* delta must be +1 or -1; else AILLIO_ERR_INVALID_ARG */

#ifdef __cplusplus
}
#endif

#endif