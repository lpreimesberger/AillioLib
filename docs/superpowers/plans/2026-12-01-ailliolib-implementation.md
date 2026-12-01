# AillioLib Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Ship an MIT-licensed C99 PlatformIO library that clean-room implements Aillio Bullet R1/R2 USB wire codecs plus a session layer (transport callbacks, arming, pacing, full telemetry parse).

**Architecture:** Layered modules — transport callbacks → R1/R2 codecs + CRC-32/MPEG-2 → session (arming/pacing/poll) → public hybrid API. Same `src/` builds for host `make test` and PlatformIO `library.json`. No USB host stack inside the library.

**Tech Stack:** C99, Makefile host tests (no third-party test framework required — tiny assert harness), PlatformIO `library.json`, MIT / Beanzilla Coffee Worldwide LLC.

**Spec:** `docs/superpowers/specs/2026-12-01-ailliolib-design.md`  
**Wire specs (after Task 1 move):** `docs/specs/aillio_bullet_r1_usb_wire_protocol_specification.md`, `docs/specs/aillio_bullet_r2_usb_wire_protocol_specification.md`

**Clean-room rule:** Implement only from those specs + the design doc. Do **not** open Artisan, RoastMonster, BulletSpy, or Thermocouple protocol sources.

---

## File Structure

| Path | Responsibility |
|------|----------------|
| `LICENSE` | MIT, Beanzilla Coffee Worldwide LLC |
| `library.json` | PlatformIO metadata |
| `.gitignore` | build/, *.o, .pio/, `*.deb` |
| `include/aillio/types.h` | models, errors, arm levels, USB IDs, common snapshot |
| `include/aillio/transport.h` | transport callback struct |
| `include/aillio/r1.h` | R1 structs + encode/parse API |
| `include/aillio/r2.h` | R2 structs + encode/parse API |
| `include/aillio/aillio.h` | session + common public API |
| `src/crc32_mpeg2.c` (+ `src/crc32_mpeg2.h`) | CRC-32/MPEG-2 |
| `src/codec_r1.c` | R1 pack/parse |
| `src/codec_r2.c` | R2 pack/parse |
| `src/session.c` (+ `src/session_internal.h` if needed) | arming, pacing, poll, caches |
| `src/aillio.c` | thin public wrappers if not folded into session.c |
| `test/test_harness.h` | assert macros, runner |
| `test/test_crc32.c` | CRC vectors |
| `test/test_codec_r2.c` | R2 encode/parse |
| `test/test_codec_r1.c` | R1 encode/parse + validity |
| `test/test_session.c` | arming, pacing, clamp, poll via mock transport |
| `test/mock_transport.c` / `.h` | byte-queue mock transport |
| `test/fixtures/*.bin` or embedded arrays | golden frames |
| `Makefile` | `make test` host build |
| `README.md`, `docs/guide.md` | consumer docs |
| `examples/mock_roaster.c` | stub usage |

---

### Task 1: Repo scaffolding & move clean-room specs

**Files:**
- Create: `LICENSE`, `.gitignore`, `library.json`, `docs/specs/`
- Move: root R1/R2 markdown → `docs/specs/` with R1 rename
- Do **not** add `cursor_*.deb`

- [ ] **Step 1: Create `.gitignore`**

```
build/
*.o
*.a
*.elf
.pio/
.vscode/
*.deb
```

- [ ] **Step 2: Write `LICENSE` (MIT, Beanzilla Coffee Worldwide LLC)**

Use standard MIT text with copyright line:
`Copyright (c) 2026 Beanzilla Coffee Worldwide LLC`

- [ ] **Step 3: Move and rename wire specs**

```bash
mkdir -p docs/specs
git mv aillio_bullet_r2_usb_wire_protocol_specification.md \
  docs/specs/aillio_bullet_r2_usb_wire_protocol_specification.md
git mv gemini-code-1796126636524.md \
  docs/specs/aillio_bullet_r1_usb_wire_protocol_specification.md
```

If files are still untracked (never committed), use `mv` then `git add`.

- [ ] **Step 4: Write `library.json`**

```json
{
  "name": "AillioLib",
  "version": "0.1.0",
  "description": "Clean-room C99 protocol library for Aillio Bullet R1/R2 USB wire protocols",
  "keywords": ["aillio", "bullet", "roaster", "usb", "protocol"],
  "authors": {
    "name": "Beanzilla Coffee Worldwide LLC"
  },
  "license": "MIT",
  "homepage": "https://github.com/lpreimesberger/AillioLib",
  "frameworks": "*",
  "platforms": "*",
  "build": {
    "includeDir": "include",
    "srcDir": "src",
    "flags": ["-std=c99"]
  }
}
```

- [ ] **Step 5: Commit**

```bash
git add LICENSE .gitignore library.json docs/specs
git commit -m "chore: scaffold AillioLib packaging and relocate wire specs"
```

---

### Task 2: Public types & transport headers

**Files:**
- Create: `include/aillio/types.h`, `include/aillio/transport.h`

- [ ] **Step 1: Write `include/aillio/types.h`**

```c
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
```

- [ ] **Step 2: Write `include/aillio/transport.h`**

```c
#ifndef AILLIO_TRANSPORT_H
#define AILLIO_TRANSPORT_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  void *ctx;
  int (*write)(void *ctx, const uint8_t *buf, size_t len, uint32_t timeout_ms);
  int (*read)(void *ctx, uint8_t *buf, size_t len, uint32_t timeout_ms);
  void (*delay_ms)(void *ctx, uint32_t ms);
  uint32_t (*now_ms)(void *ctx);
} aillio_transport_t;
/* write/read return 0 on success, negative on error; short I/O is an error */

#ifdef __cplusplus
}
#endif
#endif
```

- [ ] **Step 3: Add `aillio_model_from_vid_pid` in `src/aillio.c` (stub file OK)**

```c
#include "aillio/types.h"

aillio_model_t aillio_model_from_vid_pid(uint16_t vid, uint16_t pid) {
  if (vid != AILLIO_USB_VID) return AILLIO_MODEL_UNKNOWN;
  if (pid == AILLIO_USB_PID_R2) return AILLIO_MODEL_R2;
  if (pid == AILLIO_USB_PID_R1) return AILLIO_MODEL_R1;
  if (pid == AILLIO_USB_PID_R1_REV3) return AILLIO_MODEL_R1_REV3;
  return AILLIO_MODEL_UNKNOWN;
}
```

- [ ] **Step 4: Commit**

```bash
git add include/aillio/types.h include/aillio/transport.h src/aillio.c
git commit -m "feat: add AillioLib public types and transport interface"
```

---

### Task 3: Host test harness + Makefile

**Files:**
- Create: `Makefile`, `test/test_harness.h`, `test/test_main.c`

- [ ] **Step 1: Write `test/test_harness.h`**

```c
#ifndef AILLIO_TEST_HARNESS_H
#define AILLIO_TEST_HARNESS_H
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

static int g_failures = 0;
static int g_tests = 0;

#define TEST_CASE(name) static void name(void)
#define RUN_TEST(fn) do { \
  printf("RUN  %s\n", #fn); \
  g_tests++; \
  fn(); \
} while (0)

#define EXPECT_EQ(a, b) do { \
  long long _a = (long long)(a), _b = (long long)(b); \
  if (_a != _b) { \
    printf("  FAIL %s:%d: %s (%lld) != %s (%lld)\n", __FILE__, __LINE__, #a, _a, #b, _b); \
    g_failures++; \
  } \
} while (0)

#define EXPECT_TRUE(x) EXPECT_EQ(!!(x), 1)
#define EXPECT_MEMEQ(a, b, n) do { \
  if (memcmp((a), (b), (n)) != 0) { \
    printf("  FAIL %s:%d: memcmp %s %s\n", __FILE__, __LINE__, #a, #b); \
    g_failures++; \
  } \
} while (0)

#define EXPECT_NEAR(a, b, eps) do { \
  double _a = (double)(a), _b = (double)(b), _e = (double)(eps); \
  if (fabs(_a - _b) > _e) { \
    printf("  FAIL %s:%d: %s (%g) !~ %s (%g)\n", __FILE__, __LINE__, #a, _a, #b, _b); \
    g_failures++; \
  } \
} while (0)

#endif
```

- [ ] **Step 2: Write stub `test/test_main.c` that runs zero tests and prints summary**

```c
#include "test_harness.h"
int main(void) {
  printf("%d tests, %d failures\n", g_tests, g_failures);
  return g_failures ? 1 : 0;
}
```

- [ ] **Step 3: Write `Makefile`**

```makefile
CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -Iinclude -Isrc -Itest -g
SRC := $(wildcard src/*.c)
# Tests compile selected sources; start with aillio.c only
TEST_BIN := build/test_aillio

.PHONY: test clean
test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): test/test_main.c src/aillio.c
	mkdir -p build
	$(CC) $(CFLAGS) -o $@ test/test_main.c src/aillio.c

clean:
	rm -rf build
```

- [ ] **Step 4: Run `make test`**

Expected: `0 tests, 0 failures` exit 0

- [ ] **Step 5: Commit**

```bash
git add Makefile test/test_harness.h test/test_main.c
git commit -m "chore: add host test harness and Makefile"
```

---

### Task 4: CRC-32/MPEG-2 (TDD)

**Files:**
- Create: `src/crc32_mpeg2.h`, `src/crc32_mpeg2.c`, `test/test_crc32.c`
- Modify: `Makefile`, `test/test_main.c`

- [ ] **Step 1: Write failing test `test/test_crc32.c`**

```c
#include "test_harness.h"
#include "crc32_mpeg2.h"

TEST_CASE(test_crc_mpeg2_123456789) {
  const uint8_t data[] = "123456789";
  EXPECT_EQ(aillio_crc32_mpeg2(data, 9), 0x0376E6E7u);
}

TEST_CASE(test_crc_mpeg2_prs_command_input) {
  /* Spec: CRC over 4 cmd bytes + 4 zero bytes */
  const uint8_t in[8] = {0x30, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  EXPECT_EQ(aillio_crc32_mpeg2(in, 8), 0xD4FB26A2u);
}
```

Wire these into `test_main.c` with `RUN_TEST(...)`.

- [ ] **Step 2: Update Makefile to compile `src/crc32_mpeg2.c` + `test/test_crc32.c`; run `make test`**

Expected: FAIL (missing header/symbol) or link error

- [ ] **Step 3: Implement**

`src/crc32_mpeg2.h`:

```c
#ifndef AILLIO_CRC32_MPEG2_H
#define AILLIO_CRC32_MPEG2_H
#include <stdint.h>
#include <stddef.h>
uint32_t aillio_crc32_mpeg2(const uint8_t *data, size_t len);
#endif
```

`src/crc32_mpeg2.c`: poly `0x04C11DB7`, init `0xFFFFFFFF`, no reflect, xorout `0` (MSB-first bit processing per R2 spec).

- [ ] **Step 4: `make test` — expect PASS**

- [ ] **Step 5: Commit**

```bash
git commit -am "feat: add CRC-32/MPEG-2 used by R2 command packets"
```

---

### Task 5: R2 command encode (TDD)

**Files:**
- Create: `include/aillio/r2.h`, `src/codec_r2.c`, `test/test_codec_r2.c`
- Modify: Makefile / test_main

- [ ] **Step 1: Define R2 encode API in `include/aillio/r2.h`** (structs can be stubs initially)

```c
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
```

- [ ] **Step 2: Failing test — PRS packet bytes**

```c
TEST_CASE(test_r2_encode_prs) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_prs(out), AILLIO_OK);
  const uint8_t exp[8] = {0x30, 0x01, 0x00, 0x00, 0xA2, 0x26, 0xFB, 0xD4};
  EXPECT_MEMEQ(out, exp, 8);
}

TEST_CASE(test_r2_encode_fan_plus) {
  uint8_t out[8];
  EXPECT_EQ(aillio_r2_encode_fan_step(+1, out), AILLIO_OK);
  const uint8_t exp[8] = {0x31, 0x01, 0xAA, 0xAA, 0x5D, 0xF7, 0xC1, 0x70};
  EXPECT_MEMEQ(out, exp, 8);
}
```

(Fan CRC golden: `0x70C1F75D` LE → `5D F7 C1 70`.)

- [ ] **Step 3: Implement encode helpers in `src/codec_r2.c`**

Algorithm:
1. Write 4-byte big-endian command payload.
2. Build CRC input = payload ‖ `00 00 00 00`.
3. `crc = aillio_crc32_mpeg2(input, 8)`.
4. Store CRC little-endian in `out[4..7]`.

Also implement heater/drum/preheat encoders per R2 command table in `docs/specs/aillio_bullet_r2_usb_wire_protocol_specification.md` §2.3. Clamp preheat encode to wire range **20..350** (`OUT_OF_RANGE` otherwise). Add at least one encode golden each for heater +1, drum +1, and preheat (e.g. 200°C) using CRC computed with the Task 4 engine.

- [ ] **Step 4: `make test` PASS; commit**

```bash
git commit -am "feat: encode R2 8-byte commands with MPEG-2 CRC"
```

---

### Task 6: R2 frame parse A0/A1/A2 (TDD)

**Files:**
- Modify: `include/aillio/r2.h`, `src/codec_r2.c`, `test/test_codec_r2.c`
- Create: `test/fixtures_r2.h` with synthetic 64-byte frames

- [ ] **Step 1: Add full structs to `r2.h` matching wire offsets**

Define `aillio_r2_frame_a0_t`, `aillio_r2_frame_a1_t`, `aillio_r2_frame_a2_t` with every documented field from R2 spec §§3.1–3.3 (floats LE, uint16 LE, etc.).

```c
aillio_err_t aillio_r2_parse_frame(const uint8_t in[64],
                                   aillio_r2_frame_a0_t *a0, /* nullable */
                                   aillio_r2_frame_a1_t *a1,
                                   aillio_r2_frame_a2_t *a2,
                                   uint8_t *out_type);
```

Behavior: read `in[0]`; if A0/A1/A2 parse into corresponding non-NULL struct and set `*out_type`; if A3/A4/unknown return `AILLIO_OK_NO_UPDATE` without error; malformed length is caller's problem (always 64).

- [ ] **Step 2: Build synthetic A0 fixture in `test/fixtures_r2.h`**

Hand-craft 64 bytes: type `0xA0`, put known float `200.0f` LE at offset 4 (IBTS), heater `5` at offset 50, fan `6` at 51, drum `3` at 53, state `0x06` at 59. Use a small `write_f32_le` / `write_u16_le` helper in the test file.

- [ ] **Step 3: Failing parse test asserting those fields**

- [ ] **Step 4: Implement parsers** — use `memcpy` into local uint32/uint16 then endian helpers. Prefer portable LE readers:

```c
static uint16_t rd_u16_le(const uint8_t *p) {
  return (uint16_t)(p[0] | (p[1] << 8));
}
static float rd_f32_le(const uint8_t *p) {
  uint32_t u = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
               ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
  float f; memcpy(&f, &u, 4); return f;
}
```

Parse A1 and A2 fully per spec tables. Add at least one test each for A1 and A2 key fields + one unknown-type → `AILLIO_OK_NO_UPDATE`.

- [ ] **Step 5: `make test` PASS; commit**

```bash
git commit -am "feat: parse R2 A0/A1/A2 telemetry frames"
```

---

### Task 7: R1 encode + parse (TDD)

**Files:**
- Create: `include/aillio/r1.h`, `src/codec_r1.c`, `test/test_codec_r1.c`, `test/fixtures_r1.h`

- [ ] **Step 1: API in `r1.h`**

```c
/* commands: raw 2 or 4 bytes, no CRC */
aillio_err_t aillio_r1_encode_info1(uint8_t *out, size_t *out_len);      /* 30 02 → 2 */
aillio_err_t aillio_r1_encode_info2(uint8_t *out, size_t *out_len);      /* 89 01 */
aillio_err_t aillio_r1_encode_status1(uint8_t *out, size_t *out_len);    /* 30 01 */
aillio_err_t aillio_r1_encode_status2(uint8_t *out, size_t *out_len);    /* 30 03 */
aillio_err_t aillio_r1_encode_prs(uint8_t *out, size_t *out_len);        /* 30 01 00 00 → 4 */
aillio_err_t aillio_r1_encode_fan_step(int delta, uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_heater_step(int delta, uint8_t *out, size_t *out_len);
aillio_err_t aillio_r1_encode_drum_set(uint8_t value, uint8_t *out, size_t *out_len); /* 32 01 VAL 00 */

typedef struct { /* fields per R1 spec §§4.1–4.4 */ ... } aillio_r1_info1_t;
typedef struct { ... } aillio_r1_info2_t;
typedef struct { ... } aillio_r1_status1_t;
typedef struct { ... } aillio_r1_status2_t;

aillio_err_t aillio_r1_parse_info1(const uint8_t in[32], aillio_r1_info1_t *out);
aillio_err_t aillio_r1_parse_info2(const uint8_t in[36], aillio_r1_info2_t *out);
aillio_err_t aillio_r1_parse_status1(const uint8_t in[64], aillio_r1_status1_t *out);
/* If in[41] != 0x0A → return AILLIO_OK_NO_UPDATE and leave *out untouched */
aillio_err_t aillio_r1_parse_status2(const uint8_t in[64], aillio_r1_status2_t *out);
```

Fill structs with all documented fields from `docs/specs/aillio_bullet_r1_usb_wire_protocol_specification.md`.

- [ ] **Step 2: Tests**

- Encode PRS / fan+1 / drum_set(5) exact bytes  
- Status1 with byte41=`0x0A` parses BT float and setpoints  
- Status1 with byte41=`0x00` → `AILLIO_OK_NO_UPDATE`  
- Info2 roast counter big-endian at offsets 27..30

- [ ] **Step 3: Implement `codec_r1.c`; `make test` PASS; commit**

```bash
git commit -am "feat: encode and parse R1 host-polled protocol"
```

---

### Task 8: Mock transport

**Files:**
- Create: `test/mock_transport.h`, `test/mock_transport.c`

- [ ] **Step 1: Implement queue-based mock**

```c
typedef struct {
  uint8_t rx[4096];
  size_t rx_len, rx_pos;
  uint8_t tx[4096];
  size_t tx_len;
  uint32_t now;
} mock_transport_t;

void mock_init(mock_transport_t *m);
void mock_push_rx(mock_transport_t *m, const uint8_t *b, size_t n);
void mock_clear_tx(mock_transport_t *m);
aillio_transport_t mock_as_transport(mock_transport_t *m);
/* write appends to tx; read pulls from rx; delay_ms advances now; now_ms returns now */
```

- [ ] **Step 2: Tiny self-check in tests or separate RUN_TEST that write/read round-trips**

- [ ] **Step 3: Commit**

```bash
git commit -am "test: add mock transport for session tests"
```

---

### Task 9: Session core — init, arming, snapshot shell

**Files:**
- Create: `include/aillio/aillio.h`, expand `src/session.c` (or `src/aillio.c`)
- Create: `test/test_session.c`

- [ ] **Step 1: Define `aillio_t` and API in `aillio.h`**

`aillio.h` must umbrella-include `types.h`, `transport.h`, `r1.h`, and `r2.h` so `#include <aillio/aillio.h>` alone is enough for PlatformIO consumers.

```c
#include "aillio/types.h"
#include "aillio/transport.h"
#include "aillio/r1.h"
#include "aillio/r2.h"

/* Prefer public struct for caller-owned storage (no malloc): */
typedef struct aillio {
  aillio_transport_t transport;
  aillio_model_t model;
  aillio_arm_t arm;
  aillio_snapshot_t snap;
  aillio_r1_status1_t r1_s1;
  aillio_r1_status2_t r1_s2;
  aillio_r1_info1_t r1_i1;
  aillio_r1_info2_t r1_i2;
  aillio_r2_frame_a0_t r2_a0;
  aillio_r2_frame_a1_t r2_a1;
  aillio_r2_frame_a2_t r2_a2;
  bool r1_s1_valid, r1_s2_valid, r2_a0_valid, r2_a1_valid, r2_a2_valid;
  uint32_t last_step_ms;
  uint32_t last_prs_ms;
  aillio_err_t last_error;
} aillio_t;

aillio_err_t aillio_init(aillio_t *r, const aillio_transport_t *t, aillio_model_t model);
/* If model==AUTO → AILLIO_ERR_INVALID_ARG (caller must resolve via aillio_model_from_vid_pid) */
void aillio_shutdown(aillio_t *r);
aillio_err_t aillio_arm(aillio_t *r, aillio_arm_t level);
aillio_err_t aillio_snapshot(const aillio_t *r, aillio_snapshot_t *out);
```

- [ ] **Step 2: Tests — init rejects AUTO; arm CONTROL then snapshot without poll → `valid==false` OK; control without arm fails in later task**

Minimal now:

```c
TEST_CASE(test_init_rejects_auto) {
  aillio_t r; mock_transport_t m; mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_AUTO), AILLIO_ERR_INVALID_ARG);
}

TEST_CASE(test_arm_levels) {
  aillio_t r; mock_transport_t m; mock_init(&m);
  aillio_transport_t t = mock_as_transport(&m);
  EXPECT_EQ(aillio_init(&r, &t, AILLIO_MODEL_R2), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_IDENTIFY), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_READ), AILLIO_OK);
  EXPECT_EQ(aillio_arm(&r, AILLIO_ARM_CONTROL), AILLIO_OK);
}
```

- [ ] **Step 3: Implement init/arm/shutdown/snapshot stub (`snap.valid=false` until poll); `make test`; commit**

```bash
git commit -am "feat: add session init, arming, and snapshot shell"
```

---

### Task 10: Session poll — R2 stream + R1 request/response

**Files:**
- Modify: `src/session.c`, `test/test_session.c`

- [ ] **Step 1: API**

```c
aillio_err_t aillio_poll(aillio_t *r);
/* Requires arm >= READ. Returns AILLIO_OK, AILLIO_OK_NO_UPDATE, or errors. */
```

**Model routing:** treat `AILLIO_MODEL_R1` and `AILLIO_MODEL_R1_REV3` identically for poll/control/codec (PID differs for identify/AUTO only). Only `AILLIO_MODEL_R2` uses the R2 path.

**R2 behavior:** `read` 64 bytes (timeout 1000); parse; on A0 update `r2_a0` + common snap fields; A1/A2 update caches; unknown → `OK_NO_UPDATE`.

**R1 / R1_REV3 behavior:** encode+write Status1; read 64; parse (may NO_UPDATE); encode+write Status2; read 64; parse Status2 into Status2 cache. Common snapshot fields come from Status1/A0 only (see mapping table); Status2 is retained for escape-hatch getters (e.g. preheat target, coil fan 2). If Status1 NO_UPDATE, keep prior snap and return `OK_NO_UPDATE` (**v1: still send Status2 pair**, but do not clear prior Status1 cache).

**Common snapshot mapping:**

| `aillio_snapshot_t` | R2 source (A0) | R1 source (Status1) |
|---------------------|----------------|---------------------|
| `bt_c` / `bt_ror` | IBTS bean temp / RoR @ 4 / 8 | BT / BT RoR @ 0 / 4 |
| `probe_c` / `probe_ror` | Bean probe @ 16 / 20 | Bean probe `dt` @ 8; **`probe_ror = NAN`** |
| `heater` / `fan` / `drum` | offsets 50 / 51 / 53 | offsets 27 / 26 / 28 |
| `roast_min` / `roast_sec` | 46 / 48 | 24 / 25 |
| `state` | byte 59 | byte 29 |
| `valid` | true after successful A0 parse | true after Status1 parse with byte41==0x0A |

- [ ] **Step 2: Tests with mock**

- R2: push A0 fixture → poll → snapshot BT/heater/state match  
- R2: push `0xA3` frame → `OK_NO_UPDATE`  
- R1: script tx expectations `30 01` then `30 03`; push valid Status1/2 → snap OK  
- R1: invalid Status1 → `OK_NO_UPDATE`, previous snap retained  
- Poll at ARM_IDENTIFY → `NOT_ARMED`

- [ ] **Step 3: Implement; `make test`; commit**

```bash
git commit -am "feat: implement aillio_poll for R1 and R2"
```

---

### Task 11: Session control — pacing, clamp, drum_set

**Files:**
- Modify: `src/session.c`, `include/aillio/aillio.h`, `test/test_session.c`

- [ ] **Step 1: API**

```c
aillio_err_t aillio_prs(aillio_t *r);
aillio_err_t aillio_heater_step(aillio_t *r, int delta);
aillio_err_t aillio_fan_step(aillio_t *r, int delta);
aillio_err_t aillio_drum_step(aillio_t *r, int delta); /* R2 native; R1 maps via drum_set ± from snap */
aillio_err_t aillio_drum_set(aillio_t *r, uint8_t value);
aillio_err_t aillio_set_preheat_c(aillio_t *r, uint16_t temp_c); /* R2; R1 → UNSUPPORTED in v1 unless spec path exists */
```

Rules:
- Require `arm >= CONTROL`
- `delta` ∈ `{+1,-1}` else `INVALID_ARG`
- Pacing: steps use `last_step_ms` / `STEP_GAP_MS`; PRS uses `last_prs_ms` / `PRS_GAP_MS`; use `transport.now_ms`; on send success update timestamp
- Clamp bounds: R1 heater `0–9`, R2 heater `0–14`, fan `1–12`, drum `1–9`. **v1:** step commands and R2 synthesized `drum_set` require `snap.valid`; otherwise return `AILLIO_ERR_NO_SETPOINT`
- R2 `drum_set`: synthesize steps with `delay_ms(100)` between packets via transport; rate-limit applies to first step; subsequent synthetic steps wait using `delay_ms` + update timestamps
- R1 `drum_set`: single absolute encode

- [ ] **Step 2: Tests**

- Control without arm → `NOT_ARMED`  
- Two heater steps with `now` advance 0 → second `RATE_LIMITED`  
- Heater step at max → `OUT_OF_RANGE`  
- R2 drum_set from 3→5 writes two +1 packets with delays  
- R1 drum_set writes `32 01 05 00`

- [ ] **Step 3: Implement; `make test`; commit**

```bash
git commit -am "feat: add armed control path with pacing and clamps"
```

---

### Task 12: Escape-hatch getters + identify helpers

**Files:**
- Modify: `aillio.h`, `r1.h` usage in session, tests

- [ ] **Step 1: Add**

```c
aillio_err_t aillio_r2_get_a0(const aillio_t *r, aillio_r2_frame_a0_t *out);
aillio_err_t aillio_r2_get_a1(const aillio_t *r, aillio_r2_frame_a1_t *out);
aillio_err_t aillio_r2_get_a2(const aillio_t *r, aillio_r2_frame_a2_t *out);
aillio_err_t aillio_r1_get_status1(const aillio_t *r, aillio_r1_status1_t *out);
aillio_err_t aillio_r1_get_status2(const aillio_t *r, aillio_r1_status2_t *out);
aillio_err_t aillio_r1_fetch_info(aillio_t *r); /* ARM_IDENTIFY+; fills info caches */
```

Wrong-model calls → `UNSUPPORTED`. Missing cache → `NO_SETPOINT` or `BAD_FRAME`—use `AILLIO_ERR_NO_SETPOINT` for “not yet received”.

- [ ] **Step 2: Tests for getters + R1 info fetch tx/rx; commit**

```bash
git commit -am "feat: add model escape-hatch getters and R1 info fetch"
```

---

### Task 13: Docs, example, README polish

**Files:**
- Create: `README.md`, `docs/guide.md`, `examples/mock_roaster.c`
- Modify: design status line optional

- [ ] **Step 1: README** — what it is, clean-room notice, PlatformIO `lib_deps` git/path example, arming model, `make test`, link to `docs/specs/` and design doc. Copyright Beanzilla / MIT.

- [ ] **Step 2: `docs/guide.md`** — transport checklist, R1 vs R2, safety arming, no USB driver included.

- [ ] **Step 3: `examples/mock_roaster.c`** — init R2 + mock, arm READ, push fixture, poll, print snapshot (build target `make example` optional).

- [ ] **Step 4: Ensure `.gitignore` excludes `*.deb`; do not commit the Cursor deb.

- [ ] **Step 5: Full `make test` green; commit**

```bash
git commit -am "docs: add README, guide, and mock example"
```

---

### Task 14: Final verification checklist

- [ ] **Step 1: Run `make clean && make test`** — all tests pass

- [ ] **Step 2: Confirm no Artisan/RoastMonster files were consulted; only `docs/specs/*` + design

- [ ] **Step 3: Confirm PlatformIO shape: `include/aillio/*.h` + `src/*.c` + `library.json`

- [ ] **Step 4: Confirm LICENSE copyright Beanzilla Coffee Worldwide LLC

- [ ] **Step 5: Final commit if any fixups; summarize for human**

---

## Notes for implementers

- Prefer `isnan()` from `<math.h>` for unavailable R1 probe RoR in snapshot (`probe_ror = NAN`).
- Keep all USB host knowledge out of `src/` — VID/PID are constants only.
- When uncertain about a field name, copy the wire-spec parameter description into a comment; do not invent protocol bytes.
- Golden CRC values in this plan were computed with the MPEG-2 parameters from the R2 spec; if a test fails, fix the implementation to match the spec algorithm, not the golden (re-validate goldens only if the bit-engine was wrong).
- When committing, `git add` new files explicitly — `git commit -am` skips untracked sources.
