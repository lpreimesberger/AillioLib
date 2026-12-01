# AillioLib integration guide

## Transport checklist

Before calling `aillio_init()`, implement an `aillio_transport_t` with these callbacks:

1. **`write(ctx, buf, len, timeout_ms)`** — send exactly `len` bytes to the roaster OUT endpoint (R1: EP `0x03`; R2: host-discovered bulk OUT on configuration 1, interface 1). Return `0` on success; negative on error. Short writes are errors.
2. **`read(ctx, buf, len, timeout_ms)`** — read exactly `len` bytes from IN traffic within `timeout_ms`. Return `0` on success; negative on error. Short reads are errors (not partial success).
3. **`delay_ms(ctx, ms)`** — pacing for step/PRS gaps (`AILLIO_STEP_GAP_MS`, `AILLIO_PRS_GAP_MS` in `types.h`).
4. **`now_ms(ctx)`** — monotonic milliseconds for rate limiting inside the session.

All four callbacks must be non-NULL at `aillio_init()` time.

Constants in `include/aillio/types.h` (`AILLIO_USB_VID`, PIDs, frame length 64, timeouts) are hints for your USB layer. **Claiming the device, selecting alt settings, and performing USB transfers are your responsibility.**

### Model selection

- Pass `AILLIO_MODEL_R1`, `AILLIO_MODEL_R1_REV3`, or `AILLIO_MODEL_R2` to `aillio_init()`.
- `AILLIO_MODEL_AUTO` and `AILLIO_MODEL_UNKNOWN` are **rejected** at init; resolve the model first with `aillio_model_from_vid_pid(vid, pid)` after enumeration.
- R1 Rev3 shares the R1 codec; only USB PID differs.

### Poll loop (conceptual)

1. `aillio_arm(&r, AILLIO_ARM_READ)` (or higher).
2. Loop: read USB IN → feed via transport → `aillio_poll(&r)` until you get `AILLIO_OK` or `AILLIO_OK_NO_UPDATE`.
3. `aillio_snapshot(&r, &snap)` when `snap.valid` is true.

R1 poll issues Status1/Status2 request pairs on the wire. R2 poll consumes the next 64-byte telemetry frame from your read callback.

## R1 vs R2 (v1 library behavior)

| Topic | R1 | R2 |
|-------|----|----|
| Frame size | 64 bytes | 64 bytes |
| Integrity | Spec-defined layout | CRC-32/MPEG-2 on commands |
| Poll | Status1 + Status2 sequence | Stream of A0/A1/A2 frames |
| Drum control | Absolute `aillio_drum_set` | Step commands; library can synthesize absolute from last snapshot |
| Preheat API | `aillio_set_preheat_c` → unsupported in v1 | Supported where spec allows |
| Identify extras | `aillio_r1_fetch_info` (Info1/Info2) | Typed getters for A0/A1/A2 caches |

Use `aillio_r1_*` / `aillio_r2_*` escape hatches when you need full structs beyond `aillio_snapshot_t`.

## Safety and arming

- Start at `AILLIO_ARM_NONE` after init; raise arm only when your UI or automation policy allows.
- **Read** is required for telemetry and snapshots; **Control** is required for heater, fan, drum, and PRS.
- Arming is sticky until you change it: `aillio_arm` accepts `NONE` / `IDENTIFY` / `READ` / `CONTROL` (you may lower the level); `aillio_shutdown` clears state.
- The library enforces pacing and clamps; it does **not** implement roast recipes or alert-driven control.

Treat insufficient arming (`AILLIO_ERR_NOT_ARMED`) as expected during safe idle states.

## No USB driver included

AillioLib is protocol-only. Plan on:

- ESP32-S3 USB OTG, libusb on desktop, or another host stack in **your** project.
- Matching endpoints and 64-byte framing to the specs under [docs/specs/](specs/).

For unit tests and learning the API without hardware, use `test/mock_transport.c` or run `make example` (see `examples/mock_roaster.c`).

## Further reading

- [R1 wire specification](specs/aillio_bullet_r1_usb_wire_protocol_specification.md)
- [R2 wire specification](specs/aillio_bullet_r2_usb_wire_protocol_specification.md)
- [Design document](../superpowers/specs/2026-12-01-ailliolib-design.md)