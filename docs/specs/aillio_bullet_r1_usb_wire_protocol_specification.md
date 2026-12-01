# Aillio Bullet R1 USB Wire Protocol Specification (Clean-Room Reference)

## 1. Overview & Key Differences from Bullet R2
* **Communication Model:** Host-polled request/response (the host sends status request packets and reads fixed-length replies), rather than continuous device-pushed telemetry frames.
* **Framing & Integrity:** Raw command bytes with **no CRC-32** trailer.
* **Control Differences:** Heater range is `0–9` (vs. `0–14` on R2), and Drum speed supports direct absolute value assignment (`[0x32, 0x01, value, 0x00]`) rather than step-up/step-down increments.

---

## 2. USB Transport & Device Identification
* **Vendor ID (VID):** `0x0483` (STMicroelectronics)
* **Product IDs (PID):**
  * `0x5741` (Aillio Bullet R1 — Standard)
  * `0xA27E` (Aillio Bullet R1 — Rev 3)
* **USB Configuration:** `1`
* **USB Interface:** `1` (detach active OS/CDC kernel driver if bound)
* **Endpoints:**
  * `EP_OUT` (Host $\rightarrow$ Roaster): `0x03`
  * `EP_IN` (Roaster $\rightarrow$ Host): `0x81`

---

## 3. Outgoing Command Specification (Host $\rightarrow$ Roaster)

Commands are written directly to `EP_OUT` (`0x03`) as raw 2-byte or 4-byte payloads without checksums or padding.

### 3.1 Polling & Information Commands
| Command Name | Payload (Hex) | Expected Reply Length | Description |
| :--- | :--- | :--- | :--- |
| **Info 1 (Serial / FW)** | `30 02` | `32` bytes | Queries serial number and firmware version (typically sent once on connect). |
| **Info 2 (Roast Count)** | `89 01` | `36` bytes | Queries cumulative roast counter (typically sent once on connect). |
| **Status 1 (Primary)** | `30 01` | `64` bytes | Requests primary temperature, setpoint, and state packet. |
| **Status 2 (Secondary)** | `30 03` | `64` bytes | Requests secondary coil fan and preheat target packet. |

### 3.2 Control Commands
*Note: Heater and Fan are adjusted via relative step commands (`+1` or `-1` per packet), whereas Drum speed is set directly to an absolute target.*

| Action | Payload (Hex) | Valid Range / Notes |
| :--- | :--- | :--- |
| **PRS Button Press** | `30 01 00 00` | Advances state machine (`OFF` $\rightarrow$ `PH` $\rightarrow$ `CHARGE` $\rightarrow$ `ROASTING` $\rightarrow$ `COOLING` $\rightarrow$ `SHUTDOWN`). |
| **Fan +1** | `31 01 AA AA` | Clamped `1` to `12` |
| **Fan -1** | `31 02 AA AA` | Clamped `1` to `12` |
| **Set Drum Speed** | `32 01 <VAL> 00` | `<VAL>` = `0x01` to `0x09` (absolute target speed `1–9`) |
| **Heater +1** | `34 01 AA AA` | Clamped `0` to `9` |
| **Heater -1** | `34 02 AA AA` | Clamped `0` to `9` |

---

## 4. Incoming Telemetry Specification (Roaster $\rightarrow$ Host)

All multi-byte fields in status packets are **Little-Endian** unless explicitly noted as Big-Endian.

### 4.1 Info 1 Reply (`32` bytes, response to `0x30 0x02`)
| Offset | Type | Endianness | Description |
| :--- | :--- | :--- | :--- |
| `0..1` | `int16` | Little-Endian | Roaster Serial Number |
| `24..25` | `int16` | Little-Endian | Firmware Version |

### 4.2 Info 2 Reply (`36` bytes, response to `0x89 0x01`)
| Offset | Type | Endianness | Description |
| :--- | :--- | :--- | :--- |
| `27..30` | `uint32` | **Big-Endian** | Total Roast Counter |

### 4.3 Status 1 Reply (`64` bytes, response to `0x30 0x01`)
Recommended polling interval: `100 ms` (paired sequentially with Status 2).

* **Frame Validity Check:** Byte `41` (`uint8`) must equal `10` (`0x0A`). When idle/not roasting, the roaster intermittently emits an alternate message every ~15 seconds where byte `41 != 10`; discard those frames.

| Offset | Type | Scale / Unit | Field |
| :--- | :--- | :--- | :--- |
| `0..3` | `float` | °C | IBTS Bean Temperature (`bt`) |
| `4..7` | `float` | °C/min | IBTS Bean Temperature Rate of Rise (`bt_ror`) |
| `8..11` | `float` | °C | Bean Probe Temperature (`dt`) *(Note: `dt_ror` is not provided by R1)* |
| `16..19` | `float` | °C | Exhaust / Exit Air Temperature (`exitt`) |
| `24` | `uint8` | min | Roast Clock Minutes |
| `25` | `uint8` | sec | Roast Clock Seconds |
| `26` | `uint8` | `1–12` | Exhaust Fan Setpoint (`fan`) |
| `27` | `uint8` | `0–9` | Induction Heater Setpoint (`heater`) |
| `28` | `uint8` | `1–9` | Drum Speed Setpoint (`drum`) |
| `29` | `uint8` | enum | **Roaster State Machine** (see Section 5) |
| `32..35` | `float` | °C | IR Sensor / Internal Temp 1 (`irt`) |
| `36..39` | `float` | °C | PCB / Internal Temp 2 (`pcbt`) |
| `41` | `uint8` | `0x0A` (`10`) | Packet Validity Flag |
| `44..45` | `int16` | RPM | Exhaust Fan Tachometer (`fan_rpm`) |
| `48..49` | `int16` | V | Mains Voltage (`voltage`) |
| `52..55` | `int32` | RPM | Coil Cooling Fan 1 (`coil_fan`) |

### 4.4 Status 2 Reply (`64` bytes, response to `0x30 0x03`)
| Offset | Type | Scale / Unit | Field |
| :--- | :--- | :--- | :--- |
| `32..35` | `int32` | RPM | Coil Cooling Fan 2 (`coil_fan2`) |
| `40..41` | `uint16` | °C | Target Preheat Temperature (`pht`) |

---

## 5. Roaster State Machine Values (Status 1, Byte `29`)
| Hex | State Name | Description |
| :--- | :--- | :--- |
| `0x00` | `OFF` | Idle / Off |
| `0x02` | `PRE-HEATING` | Heating toward target preheat temperature (`pht`) |
| `0x04` | `CHARGE` | Preheat complete; ready for green coffee charge |
| `0x06` | `ROASTING` | Active roast cycle |
| `0x08` | `COOLING` | Cooling tray / bean drop cycle |
| `0x09` | `SHUTDOWN` | Cool-down complete / shutting down |