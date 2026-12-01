# AillioLib Design

**Date:** 2026-12-01  
**Status:** Approved — implementation plan in `docs/superpowers/plans/2026-12-01-ailliolib-implementation.md`  
**License:** MIT  
**Copyright:** Beanzilla Coffee Worldwide LLC  

## Goal

Build a clean-room, MIT-licensed C99 protocol library for Aillio Bullet R1 and R2 USB wire protocols. The library must be importable directly by PlatformIO projects, dual-buildable for host unit tests and embedded consumers, and implemented only from the clean-room specs in this repository—never from Artisan, RoastMonster/BulletSpy, or other contaminated sources.

## Non-Goals (v1)

- Real USB host drivers (ESP32-S3 OTG, libusb backends, etc.)
- GUIs, roast profiles, recipe engines
- Automatic heater/PRS actions driven by alerts or background policy
- C++-only or Arduino-only core APIs

## Constraints

- **Clean-room:** Implement exclusively from:
  - The R1/R2 wire-protocol specifications listed below (moved into `docs/specs/` during setup)
  - This design document

**Authoritative wire specs (current paths → planned paths):**

| Model | Current path | Planned path after move |
|-------|--------------|-------------------------|
| R2 | `aillio_bullet_r2_usb_wire_protocol_specification.md` (repo root) | `docs/specs/aillio_bullet_r2_usb_wire_protocol_specification.md` |
| R1 | `gemini-code-1796126636524.md` (repo root; clean-room R1 reference) | `docs/specs/aillio_bullet_r1_usb_wire_protocol_specification.md` |
- **Language:** Pure C99 in the library core
- **Consumer:** PlatformIO via `library.json` / `lib_deps` (git or path)
- **Primary later consumer:** Thermocouple / Beanzilla firmware (PolyForm product may consume this MIT library)
- **Hardware reality:** Team has an R2 today; R1 is still fully supported in the API/codec

## Architecture Overview

Layered modules:

1. **Transport** — caller-supplied read/write/delay/now callbacks (no USB stack inside the lib)
2. **Codec** — R1/R2 command packing, telemetry parsing, R2 CRC-32/MPEG-2
3. **Session** — model binding, arming levels, pacing, clamping, poll/stream pump, cached snapshots
4. **Public API** — hybrid unified handle + model-specific escape hatches

```
App / PlatformIO firmware
        │
        ▼
   aillio.h (public)
        │
   session.c  ── arming, pacing, poll
        │
   codec_r1.c / codec_r2.c / crc32_mpeg2.c
        │
   transport.h callbacks ──► caller's USB (or mock)
```

## Repository Layout

```
AillioLib/
  library.json
  LICENSE                 # MIT, Beanzilla Coffee Worldwide LLC
  README.md
  .gitignore              # build artifacts; exclude unrelated binaries (e.g. .deb)
  include/aillio/
    aillio.h              # umbrella public API
    types.h               # models, states, errors, common snapshot
    transport.h           # transport callback struct
    r1.h                  # R1 escape hatch / full structs
    r2.h                  # R2 escape hatch / full structs
  src/
    aillio.c
    session.c
    codec_r1.c
    codec_r2.c
    crc32_mpeg2.c
  test/                   # host unit tests + golden frames
  examples/               # mock transport / stub roaster
  docs/
    specs/                # authoritative clean-room wire specs
    ...                   # user guide, API overview, safety notes
    superpowers/specs/    # this design doc
```

USB VID/PID constants and endpoint hints are published as header metadata. Claiming interfaces and performing USB transfers remain outside the library.

## Public API

### Lifecycle

- `aillio_init(roaster, transport, model)` — bind transport callbacks and model (`R1`, `R1_REV3`, `R2`, or `AUTO`). The `roaster` object is **caller-owned storage** (no heap allocation required inside the library).
- `AUTO` is resolved by a **caller-facing VID/PID → model helper** before or during init. Transport has no bus-enumeration channel; the session always binds a concrete model after resolve.
- `R1` vs `R1_REV3` differ only by USB PID for identify/AUTO; they share the same R1 codec and session behavior.
- `aillio_shutdown(roaster)` — clear arming and cached frames.

### Arming

Sticky, application-driven levels (ratchet via explicit `aillio_arm`). **Higher levels include lower ones:** `CONTROL` ⊇ `READ` ⊇ `IDENTIFY`.

| Level | Allowed |
|-------|---------|
| `IDENTIFY` | VID/PID helpers, R1 Info1/Info2 (and equivalent identify-only paths) |
| `READ` | Telemetry poll/parse and snapshot access |
| `CONTROL` | Heater/fan/drum/PRS/preheat commands |

Insufficient arming returns `AILLIO_ERR_NOT_ARMED`. The library never auto-issues heat or PRS.

### Common roast path

- `aillio_poll(roaster)` — R1: Status1 then Status2 request/response pair; R2: read/parse next 64-byte IN frame(s).
- `aillio_snapshot(roaster, &snap)` — common view: bean temp, RoR, probe (when available), state, heater/fan/drum setpoints, roast clock, model.
- Controls: `prs`, `heater_step(±1)`, `fan_step(±1)`, drum step/set (see model behavior), `set_preheat_c` where supported.

### Escape hatches

- `aillio_r1_*` / `aillio_r2_*` for full typed frames (R2 A0/A1/A2; R1 info/status structs).
- Standalone `aillio_encode_*` / `aillio_parse_*` for offline/unit-test use without a live session.

### Transport interface

```c
typedef struct {
  void *ctx;
  int (*write)(void *ctx, const uint8_t *buf, size_t len, uint32_t timeout_ms);
  int (*read)(void *ctx, uint8_t *buf, size_t len, uint32_t timeout_ms);
  void (*delay_ms)(void *ctx, uint32_t ms);
  uint32_t (*now_ms)(void *ctx);
} aillio_transport_t;
```

**Default I/O timeout:** 1000 ms for session read/write calls (matches R2 wire spec; used for R1 as well unless the caller passes a different timeout through a future explicit override—v1 may simply use 1000 ms everywhere).

Errors are explicit enums, including timeout, short I/O, bad frame, CRC failure, not armed, rate limited, out of range, and unsupported-on-model.

## Session, Pacing & Model Behavior

### Session state

Model, arm level, last common snapshot, last full R1/R2 frame caches, last command timestamps, sticky last error.

### Pacing (library policy for both models)

R2 wire spec documents ≥100 ms between successive step packets and ≥500 ms between PRS presses. R1 wire spec does not define inter-command send delays (it only recommends ~100 ms Status1/Status2 poll cadence). **AillioLib applies the R2 send-pacing limits as library policy for both R1 and R2** so control APIs behave consistently:

- Step commands (heater/fan/drum): ≥100 ms between successive step packets; faster → `AILLIO_ERR_RATE_LIMITED` (no send).
- PRS: ≥500 ms between presses; faster → rate limited.
- No library-owned threads; poll cadence is caller-driven via `aillio_poll`.

### Clamping

- R1 heater 0–9; R2 heater 0–14; fan 1–12; drum 1–9.
- Steps that would exit range → `AILLIO_ERR_OUT_OF_RANGE` (no send).
- R1 drum: absolute set (`drum_set`).
- R2 drum: wire protocol is step-only. **v1 common API includes absolute `drum_set` for both models**; on R2 the session synthesizes ±1 steps from the last known setpoint (requires READ+CONTROL and a valid snapshot). If setpoint is unknown, return an error rather than guessing.

### R1 vs R2 I/O

- **R2:** Continuous 64-byte frames on EP_IN. `aillio_poll` reads one frame and dispatches `0xA0` / `0xA1` / `0xA2` into typed caches. `0xA3`/`0xA4`/unknown types are ignored without failing the session. Commands are 8-byte packets (4-byte payload + CRC-32/MPEG-2 little-endian trailer) per spec.
- **R1:** Host-polled; no CRC. Status1 validity requires byte 41 == `0x0A`; invalid/idle alternate frames are discarded **without failing the session**—prior snapshot/caches remain unchanged and `aillio_poll` returns success with a “no update” / unchanged indication (exact API flag or return code chosen in planning, but must not wipe state or surface as hard `BAD_FRAME` for expected idle alternates). Info1/Info2 used on identify path.
- **Identify:** R1 uses Info queries; R2 relies on VID/PID (+ optional legacy query opcodes exposed but not required for normal telemetry).

## Telemetry Fidelity

Full wire fidelity for documented fields:

- R1: Info1, Info2, Status1, Status2 structs
- R2: Frame A0, A1, A2 structs

Common snapshot getters sit on top of these caches. Apps that only need roast-core fields use the common path; diagnostics use escape hatches.

## Testing & Dual Build

- Same `src/` builds as:
  - PlatformIO library (`library.json`, include path `include/`)
  - Host test binary (CMake or Makefile) with mock transport
- Host tests cover: CRC-32/MPEG-2 vectors; R1 encode/parse + validity drop; R2 A0/A1/A2 parse; command packing; arming denials; rate-limit and clamp behavior
- Golden byte fixtures derived from the clean-room specs (not from contaminated projects)
- CI-friendly without real USB hardware

## Documentation & Packaging

- `README.md`: PlatformIO install, quickstart with mock transport, arming model, R1 vs R2 differences
- `docs/`: API overview, safety/arming, how to plug in a USB transport later
- `docs/specs/`: moved R1/R2 clean-room specifications (authoritative)
- MIT `LICENSE` with copyright **Beanzilla Coffee Worldwide LLC**
- Do not ship unrelated binaries (e.g. Cursor `.deb`) in the library tree

## Success Criteria

1. PlatformIO project can depend on AillioLib and `#include <aillio/aillio.h>` in C.
2. Host tests pass without hardware, exercising both models’ codecs and session guards.
3. Control path requires explicit `CONTROL` arming and respects spec pacing/clamps.
4. Implementation provenance is clean-room (specs + this design only).
5. MIT license and Beanzilla copyright are correct in LICENSE and headers.

## Implementation Notes for Planning

- Prefer small focused translation units matching the layout above.
- Keep transport ignorance absolute: no ESP-IDF/Arduino includes in `src/`.
- Expose enough raw encode/parse entry points that tests never need a fake “device” beyond byte buffers + mock transport.
- During implementation setup: move and rename the root-level specs per the table above (`gemini-code-*.md` → `docs/specs/aillio_bullet_r1_usb_wire_protocol_specification.md`), and fix README links. Do not commit unrelated binaries (e.g. `.deb`).
