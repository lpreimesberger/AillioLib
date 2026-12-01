/*
 * Conceptual R2 session demo: mock transport + synthetic A0 frame.
 * Build: make example
 */
#include <stdio.h>
#include <stdlib.h>

#include "aillio/aillio.h"
#include "fixtures_r2.h"
#include "mock_transport.h"

static const char *err_str(aillio_err_t e)
{
  switch (e) {
  case AILLIO_OK: return "OK";
  case AILLIO_OK_NO_UPDATE: return "OK_NO_UPDATE";
  case AILLIO_ERR_INVALID_ARG: return "INVALID_ARG";
  case AILLIO_ERR_NOT_ARMED: return "NOT_ARMED";
  case AILLIO_ERR_RATE_LIMITED: return "RATE_LIMITED";
  case AILLIO_ERR_OUT_OF_RANGE: return "OUT_OF_RANGE";
  case AILLIO_ERR_UNSUPPORTED: return "UNSUPPORTED";
  case AILLIO_ERR_TIMEOUT: return "TIMEOUT";
  case AILLIO_ERR_IO: return "IO";
  case AILLIO_ERR_BAD_FRAME: return "BAD_FRAME";
  case AILLIO_ERR_CRC: return "CRC";
  case AILLIO_ERR_NO_SETPOINT: return "NO_SETPOINT";
  case AILLIO_ERR_UNKNOWN_MODEL: return "UNKNOWN_MODEL";
  default: return "?";
  }
}

int main(void)
{
  mock_transport_t mock;
  uint8_t frame[AILLIO_FRAME_LEN];
  aillio_t roaster;
  aillio_snapshot_t snap;
  aillio_err_t err;

  mock_init(&mock);
  aillio_transport_t transport = mock_as_transport(&mock);

  err = aillio_init(&roaster, &transport, AILLIO_MODEL_R2);
  if (err != AILLIO_OK) {
    fprintf(stderr, "aillio_init: %s\n", err_str(err));
    return EXIT_FAILURE;
  }

  err = aillio_arm(&roaster, AILLIO_ARM_READ);
  if (err != AILLIO_OK) {
    fprintf(stderr, "aillio_arm(READ): %s\n", err_str(err));
    return EXIT_FAILURE;
  }

  fixtures_r2_a0_key_fields(frame);
  mock_push_rx(&mock, frame, sizeof(frame));

  err = aillio_poll(&roaster);
  if (err != AILLIO_OK) {
    fprintf(stderr, "aillio_poll: %s\n", err_str(err));
    return EXIT_FAILURE;
  }

  err = aillio_snapshot(&roaster, &snap);
  if (err != AILLIO_OK) {
    fprintf(stderr, "aillio_snapshot: %s\n", err_str(err));
    return EXIT_FAILURE;
  }

  printf("mock R2 snapshot: valid=%d bt_c=%.1f heater=%u fan=%u drum=%u state=0x%02X\n",
         snap.valid ? 1 : 0, snap.bt_c, snap.heater, snap.fan, snap.drum,
         (unsigned)snap.state);

  aillio_shutdown(&roaster);
  return EXIT_SUCCESS;
}