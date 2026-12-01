# AillioLib

AillioLib is a clean-room, MIT-licensed **C99 protocol library** for the Aillio Bullet **R1** and **R2** USB wire protocols. It handles framing, CRC (R2), telemetry parsing, and paced control commands. **It does not include a USB host stack**—your firmware or application supplies read/write/delay callbacks via `aillio/transport.h`.

## Clean-room notice

This library is implemented **only** from the wire-protocol specifications and design documents in this repository:

- [R1 wire spec](docs/specs/aillio_bullet_r1_usb_wire_protocol_specification.md)
- [R2 wire spec](docs/specs/aillio_bullet_r2_usb_wire_protocol_specification.md)
- [Design](docs/superpowers/specs/2026-12-01-ailliolib-design.md)
- [Implementation plan](docs/superpowers/plans/2026-12-01-ailliolib-implementation.md)

**Do not** derive behavior from Artisan, RoastMonster, BulletSpy, or other third-party roaster software. Those sources are out of scope for this project.

## PlatformIO

Add the library via git or a local path in `platformio.ini`:

```ini
[env:your_board]
lib_deps =
  https://github.com/lpreimesberger/AillioLib.git
; or, during local development:
;  AillioLib = file://../AillioLib
```

`library.json` exposes `include/` and `src/` with C99 flags. Wire your USB bulk/interrupt I/O into an `aillio_transport_t` before calling `aillio_init()`.

## Arming model

Operations are gated by explicit **arming levels** (`aillio_arm`). Higher levels include lower ones:

| Level | `aillio_arm_t` | Typical use |
|-------|----------------|-------------|
| Identify | `AILLIO_ARM_IDENTIFY` | VID/PID, R1 Info1/Info2 |
| Read | `AILLIO_ARM_READ` | `aillio_poll`, `aillio_snapshot` |
| Control | `AILLIO_ARM_CONTROL` | Heater/fan/drum steps, PRS, preheat (where supported) |

Calls that require a higher arm level return `AILLIO_ERR_NOT_ARMED`. The library never auto-arms or auto-fires heat/PRS.

See [docs/guide.md](docs/guide.md) for transport setup, R1 vs R2 differences, and safety notes.

## Host development

```bash
make test          # unit tests (host gcc)
make example       # mock R2 poll demo (no hardware)
```

## Example without hardware

`examples/mock_roaster.c` uses `test/mock_transport.c` to inject a synthetic R2 A0 frame, poll once, and print the snapshot. Run `make example`.

## License

MIT License — Copyright (c) 2026 **Beanzilla Coffee Worldwide LLC**. See [LICENSE](LICENSE).