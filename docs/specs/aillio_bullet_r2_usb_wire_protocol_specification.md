# Aillio Bullet R2 USB Wire Protocol Specification

## 1. Overview & Transport Layer
The Aillio Bullet R2 communicates over raw USB using bulk/interrupt endpoints rather than a standard CDC virtual serial port.

* **USB Vendor ID (VID):** `0x0483`
* **USB Product ID (PID):** `0xA4CD`
* **USB Configuration:** `1`
* **USB Interface:** `1` (Alternate Setting `0`)
  * *Host Note:* If the host OS automatically binds a CDC or generic driver to Interface `1`, it must be detached before claiming the interface.
* **Endpoints:**
  * `EP_OUT` (Host $\rightarrow$ Roaster): Used for sending 8-byte control commands.
  * `EP_IN` (Roaster $\rightarrow$ Host): Used for receiving continuous 64-byte telemetry frames.
* **I/O Timeout:** `1000 ms`
* **Byte Order (Endianness):**
  * **Incoming Telemetry Frames (`EP_IN`):** Little-Endian.
  * **Outgoing Command Payloads (`EP_OUT`):** Big-Endian command bytes followed by a Little-Endian 32-bit CRC.

---

## 2. Outgoing Command Protocol (Host $\rightarrow$ Roaster)

All commands sent to `EP_OUT` are strictly **8 bytes** in length: a 4-byte command payload followed by a 4-byte checksum.

### 2.1 Packet Structure
| Byte Offset | Size | Endianness | Description |
| :--- | :--- | :--- | :--- |
| `0..3` | 4 Bytes | Big-Endian | Command Opcode & Parameters |
| `4..7` | 4 Bytes | Little-Endian | 32-bit Checksum (CRC-32) |

### 2.2 Checksum Specification (CRC-32)
The 4-byte checksum in bytes `4..7` is calculated using a standard **CRC-32/MPEG-2** algorithm:
* **Polynomial:** `0x04C11DB7`
* **Initial Value:** `0xFFFFFFFF`
* **Input Reflection / Output Reflection:** None (MSB-first / big-endian word processing)
* **Final XOR Value:** `0x00000000`
* **Input Data:** An 8-byte buffer consisting of the 4 command bytes (`0..3`) followed by four zero bytes (`0x00, 0x00, 0x00, 0x00`), processed as two 32-bit big-endian words.
* **Output Encoding:** The resulting 32-bit unsigned integer is written into bytes `4..7` in **Little-Endian** order.

### 2.3 Command Reference Table
Control parameters (Heater, Fan, Drum) use relative step commands (`+1` or `-1` per packet) rather than absolute value setters. When issuing multiple sequential step commands (e.g., jumping from level 2 to level 7), insert a **`100 ms` delay** between packets so the roaster controller registers each step.

| Command | 4-Byte Payload (Hex) | Valid Range / Behavior |
| :--- | :--- | :--- |
| **PRS Button Press** | `30 01 00 00` | Advances the roaster state machine through its sequential cycle (`OFF` $\rightarrow$ `PRE-HEATING` $\rightarrow$ `CHARGE` $\rightarrow$ `ROASTING` $\rightarrow$ `COOLDOWN` $\rightarrow$ `OFF`). Wait **`500 ms`** between consecutive presses. |
| **Fan Speed +1** | `31 01 AA AA` | Increments fan setting by 1 (valid range: `1` to `12`). |
| **Fan Speed -1** | `31 02 AA AA` | Decrements fan setting by 1 (valid range: `1` to `12`). |
| **Drum Speed +1** | `32 01 AA AA` | Increments drum speed setting by 1 (valid range: `1` to `9`). |
| **Drum Speed -1** | `32 02 AA AA` | Decrements drum speed setting by 1 (valid range: `1` to `9`). |
| **Heater Power +1** | `34 01 AA AA` | Increments induction heater setting by 1 (valid range: `0` to `14`). |
| **Heater Power -1** | `34 02 AA AA` | Decrements induction heater setting by 1 (valid range: `0` to `14`). |
| **Set Preheat Temp** | `35 00 <MSB> <LSB>` | Sets target preheat temperature in °C (valid range: `20` to `350`). Bytes `2` and `3` hold the temperature as an unsigned 16-bit big-endian integer. |

*(Note: Legacy query opcodes `0x30 0x02`, `0x89 0x01`, `0x30 0x01`, and `0x30 0x03` exist in the protocol command space, but polling is unnecessary on the R2 as telemetry streams continuously on `EP_IN`.)*

---

## 3. Incoming Telemetry Protocol (Roaster $\rightarrow$ Host)

The roaster continuously transmits **64-byte packets** on `EP_IN`. Byte `0` identifies the frame type. All multi-byte numeric fields are **Little-Endian**.

* `0xA0`: Primary Temperatures, Setpoints & Roast State
* `0xA1`: Cooling/Induction Fans, Drum RPM, Buttons & Error Registers
* `0xA2`: Induction Power, IGBT & Mains Electrical Telemetry
* `0xA3` / `0xA4`: Reserved/Auxiliary frames (64 bytes, ignored by standard telemetry parsers)

### 3.1 Frame `0xA0`: Temperatures, Setpoints & State
| Offset | Size | Type | Scale / Unit | Parameter Description |
| :--- | :--- | :--- | :--- | :--- |
| `0` | 1B | `uint8` | `0xA0` | Frame Type Identifier |
| `1..3` | 3B | — | — | Reserved / Header Padding |
| `4..7` | 4B | `float32` | °C | IBTS Infrared Bean Temperature |
| `8..11` | 4B | `float32` | °C/min | IBTS Bean Temperature Rate of Rise (RoR) |
| `12..15` | 4B | `float32` | °C | IBTS Sensor Ambient Temperature |
| `16..19` | 4B | `float32` | °C | Bean Probe (Thermocouple) Temperature |
| `20..23` | 4B | `float32` | °C/min | Bean Probe Temperature Rate of Rise (RoR) |
| `24..27` | 4B | `float32` | kWh / Wh | Energy Consumed During Current Roast |
| `28..31` | 4B | `float32` | Pa | Differential Air Pressure |
| `32..33` | 2B | `uint16` | RPM | Exhaust Fan Speed |
| `34..35` | 2B | `uint16` | `÷ 10.0` (°C) | Inlet Air Temperature |
| `36..37` | 2B | `uint16` | `÷ 10.0` (°C) | Hot Air Temperature |
| `38..39` | 2B | `uint16` | `÷ 10.0` (°C) | Exhaust Air Temperature |
| `40..41` | 2B | `uint16` | `÷ 10.0` (hPa) | Absolute Atmospheric Pressure |
| `42..43` | 2B | `uint16` | `÷ 10.0` (%) | Roaster Relative Humidity |
| `44..45` | 2B | `uint16` | `÷ 10.0` (°C) | Humidity Sensor Temperature |
| `46` | 1B | `uint8` | minutes | Roast Timer Minutes |
| `47` | 1B | `uint8` | flag | Crack Mark Button Flag |
| `48` | 1B | `uint8` | seconds | Roast Timer Seconds |
| `49` | 1B | — | — | Reserved / Padding |
| `50` | 1B | `uint8` | `0–14` | Current Heater Power Setpoint (`PSet`) |
| `51` | 1B | `uint8` | `1–12` | Current Exhaust Fan Setpoint (`FSet`) |
| `52` | 1B | `uint8` | raw | Hot Air Setpoint (`HASet`) |
| `53` | 1B | `uint8` | `1–9` | Current Drum Speed Setpoint (`DSet`) |
| `54` | 1B | `uint8` | count | `r_count` |
| `55` | 1B | `uint8` | index | First Crack Sample Index |
| `56` | 1B | `uint8` | count | First Crack Detected Count |
| `57` | 1B | `uint8` | enum | Roasting Mode (`0` = Manual, non-zero = Recipe) |
| `58` | 1B | `uint8` | bitfield | General Status Flags |
| `59` | 1B | `uint8` | enum | **Roaster State Machine** (see Section 3.4) |
| `60..63` | 4B | — | — | Trailing / Frame Checksum |

### 3.2 Frame `0xA1`: Fans, Drum Tachometer & Diagnostics
| Offset | Size | Type | Scale / Unit | Parameter Description |
| :--- | :--- | :--- | :--- | :--- |
| `0` | 1B | `uint8` | `0xA1` | Frame Type Identifier |
| `1..3` | 3B | — | — | Reserved / Header Padding |
| `4` | 1B | `uint8` | count | Active Error Count |
| `5..7` | 3B | `uint8[3]` | raw | Auxiliary Diagnostic Bytes (`u8_1`, `u8_2`, `u8_3`) |
| `8..11` | 4B | `uint8[4]` | raw | Error Slot 1: `[Category, Type, Info, Value]` |
| `12..15` | 4B | `uint8[4]` | raw | Error Slot 2: `[Category, Type, Info, Value]` |
| `16..17` | 2B | `uint16` | PWM duty | Coil Fan 1 Duty Cycle |
| `18..19` | 2B | `uint16` | PWM duty | Coil Fan 2 Duty Cycle |
| `20..21` | 2B | `uint16` | PWM duty | Induction Fan 1 Duty Cycle |
| `22..23` | 2B | `uint16` | PWM duty | Induction Fan 2 Duty Cycle |
| `24..25` | 2B | `uint16` | PWM duty | Induction Blower Duty Cycle |
| `26..27` | 2B | `uint16` | PWM duty | ICF1 Fan Duty Cycle |
| `28..29` | 2B | `uint16` | PWM duty | Exhaust Blower Duty Cycle |
| `30..31` | 2B | `uint16` | PWM duty | Vibrator Motor Duty Cycle |
| `32..33` | 2B | `uint16` | — | Reserved (`u16_1`) |
| `34..35` | 2B | `uint16` | RPM | Coil Fan 1 Speed |
| `36..37` | 2B | `uint16` | RPM | Coil Fan 2 Speed |
| `38..39` | 2B | `uint16` | RPM | Induction Fan 1 Speed |
| `40..41` | 2B | `uint16` | RPM | Induction Fan 2 Speed |
| `42..43` | 2B | `uint16` | RPM | Induction Blower Speed |
| `44..45` | 2B | `uint16` | RPM | ICF1 Fan Speed |
| `46..47` | 2B | `uint16` | RPM | IBTS Cooling Fan Speed |
| `48..49` | 2B | `uint16` | RPM | Roast Drum Rotation Speed |
| `50..51` | 2B | `uint16` | — | Reserved (`u16_3`) |
| `52..53` | 2B | `uint16` | flags | Control Board Critical Fault Flags |
| `54..57` | 4B | — | — | Reserved / Padding |
| `58..59` | 2B | `uint16` | bitmask | Front Panel Button State Bitmask |
| `60..63` | 4B | — | — | Trailing / Frame Checksum |

### 3.3 Frame `0xA2`: Induction Power & Electrical Telemetry
| Offset | Size | Type | Scale / Unit | Parameter Description |
| :--- | :--- | :--- | :--- | :--- |
| `0` | 1B | `uint8` | `0xA2` | Frame Type Identifier |
| `1..3` | 3B | — | — | Reserved / Header Padding |
| `4..5` | 2B | `uint16` | W | Target Power Setpoint (Watts) |
| `6..7` | 2B | `uint16` | `÷ 100.0` (Hz) | AC Mains Line Frequency |
| `8..9` | 2B | `uint16` | Hz | IGBT Switching Frequency |
| `10..11` | 2B | `uint16` | flags | IGBT Fault / Error Register |
| `12..13` | 2B | `uint16` | `÷ 10.0` (°C) | IGBT Temperature Sensor 1 |
| `14..15` | 2B | `uint16` | `÷ 10.0` (°C) | IGBT Temperature Sensor 2 |
| `16..17` | 2B | `uint16` | seconds | Elapsed Time in Current State |
| `18..19` | 2B | `uint16` | bitfield | Power Board Status Register |
| `20..21` | 2B | `uint16` | bitfield | Power Board Error Register |
| `22..23` | 2B | `uint16` | `÷ 10.0` (W) | Measured Active Power |
| `24..25` | 2B | `uint16` | `÷ 10.0` (VAR) | Measured Reactive Power |
| `26..27` | 2B | `uint16` | `÷ 10.0` (VA) | Measured Apparent Power |
| `28..29` | 2B | `uint16` | `÷ 10.0` (V) | AC Mains Voltage RMS |
| `30..31` | 2B | `uint16` | `÷ 1000.0` (A) | AC Mains Current RMS |
| `32..33` | 2B | `uint16` | Wh | Cumulative Energy Accumulator |
| `34..41` | 8B | `uint16[4]` | raw | Auxiliary Telemetry (`u16_1` through `u16_4`) |
| `42..43` | 2B | `uint8[2]` | raw | Auxiliary Telemetry (`u8_5`, `u8_6`) |
| `44..47` | 4B | `uint32` | raw | Auxiliary Telemetry (`u32_7`) |
| `48..59` | 12B | `float32[3]` | raw | Auxiliary Telemetry (`f32_8`, `f32_9`, `f32_10`) |
| `60..63` | 4B | — | — | Trailing / Frame Checksum |

### 3.4 State Machine Enumeration (Frame `0xA0`, Byte `59`)
| Value (Hex) | State Name | Description |
| :--- | :--- | :--- |
| `0x00` | `OFF` | Machine idle; ready to accept preheat command or PRS press. |
| `0x02` | `PRE-HEATING` | Heating drum toward target preheat temperature. |
| `0x03` | `STABILIZING` | Holding near target preheat temperature. |
| `0x04` | `CHARGE` / `READY_TO_ROAST` | Preheat complete; ready for green coffee charge. |
| `0x06` | `ROASTING` | Active roast cycle in progress. |
| `0x07` | `COOLDOWN` | Roast ended / beans dropped; initial cooldown phase. |
| `0x08` | `COOLING` / `BACK_TO_BACK` | Cooling tray fan active / ready for back-to-back roast. |
| `0x09` | `SHUTDOWN` | Cooling complete; shutting down. |
| `0x0B` | `POWER_ON_RESET` | Controller initialization state after power-on. |

#### PRS State Transition Sequence
Sending the **PRS Button Press** command (`0x30 0x01 0x00 0x00`) cycles the roaster forward through the primary operational states:
$$\text{OFF (0x00)} \xrightarrow{\text{PRS}} \text{PRE-HEATING (0x02)} \xrightarrow{\text{PRS}} \text{CHARGE (0x04)} \xrightarrow{\text{PRS}} \text{ROASTING (0x06)} \xrightarrow{\text{PRS}} \text{COOLDOWN (0x07)} \xrightarrow{\text{PRS}} \text{OFF (0x00)}$$