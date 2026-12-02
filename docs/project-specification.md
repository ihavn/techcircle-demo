# Requirements Specification: ESP32 Analog Barometer

## 1. Purpose

The system measures ambient pressure using a Bosch BME680 sensor and displays
the reading on an analog dial driven by a bipolar stepper motor and a
TB6612FNG dual H-bridge.

The firmware uses ESP-IDF and FreeRTOS. Application logic belongs in `main/`;
hardware access belongs in `components/hal/`.

## 2. Functional Requirements

- **FR-01 (Startup and position reference):**
  After power-up, the firmware shall treat the needle position as unknown until
  homing succeeds. The homing method is to drive toward the mechanical
  zero stop, establish the zero position (`960.0 hPa`) **at the stop** (product
  decision 2026-12-02; the X27 datasheet's 5-degree back-off procedure is
  intentionally not used), then put the driver in standby. The proposed count
  of 650 steps and direction `-1` are **not
  approved for hardware use until validated** against the exact motor variant,
  drive sequence, coil wiring, safe step rate, stop direction, and dial
  mechanics. The X27 datasheet describes a 315-degree internal stop and
  1/3-degree partial-step resolution; confirm how the selected drive sequence
  maps to the proposed step count and dial range. If homing or standby fails,
  log the error, treat the position as unknown, and inhibit normal needle
  movement until homing succeeds.

- **FR-02 (Sampling interval):**
  A dedicated FreeRTOS task shall sample pressure every 2 seconds on a
  fixed-rate schedule, measured from scheduled sample start to scheduled
  sample start. A failed read shall be logged and skipped; it shall not command
  needle movement or change the next scheduled sample time. If an operation
  overruns its interval, skip missed samples rather than issuing back-to-back
  catch-up reads.

- **FR-03 (Pressure-to-dial mapping):**
  The proposed mapping is `960.0 hPa` to step `0` and `1040.0 hPa` to step
  `600`, using:

  ```text
  target_step = clamp((int32_t)((pressure_hpa - 960.0f) * 7.5f), 0, 600)
  ```

  The integer conversion truncates toward zero, as specified by the C cast.
  The mapping and 600-step travel are **pending validation** against the actual
  motor drive mode and dial mechanics. Do not energize the motor using this
  range until its safe travel has been confirmed. Reject non-finite pressure
  readings as invalid; do not convert or move for an invalid reading.

- **FR-04 (Deadband and position tracking):**
  Move the needle only when the target differs from the known current position
  by at least 2 validated motor steps. Update the tracked position only after
  successful step operations. If a motor step fails, treat the position as
  unknown and require successful homing before resuming normal movement.

- **FR-05 (Standby and holding position):**
  After a successful movement, place the TB6612FNG in standby (`STBY = 0`) to
  de-energize the motor. The pointer must remain within the required display
  tolerance while unpowered; this behavior requires hardware validation. If
  standby fails, log the error and do not claim the motor is safely
  de-energized.

## 3. Error Handling

- **ER-01 (Sensor initialization or read failure):**
  If sensor initialization fails, log the error and do not start normal
  sampling or claim a valid pressure reading. If
  `hal_bme680_read_pressure()` returns an error, log a warning, preserve the
  current position if it is known, and do not command the motor.

- **ER-02 (Motor initialization, homing, or step failure):**
  Log the failure. If homing or a step fails, treat the position as unknown
  and inhibit further position-based movement until homing succeeds. Attempt
  to put the driver in standby after a motion failure; report a standby failure
  separately.

- **ER-03 (Invalid pressure):**
  Reject non-finite pressure values, log the invalid reading, and do not
  calculate or command a new needle position.

## 4. Measurement and Display Requirements

The initial firmware shall interpret the sensor measurement as raw local
station pressure; it shall not apply sea-level or altitude compensation.
Application code shall not add averaging or filtering in the initial version.

The selected BME680 driver is the official Bosch BME68x Sensor API (C,
BSD-3-Clause), wrapped inside `components/hal/` so that no Bosch or ESP-IDF
headers leak into the application layer. The sensor shall be configured
explicitly as follows (datasheet weather-monitoring profile): forced mode,
temperature oversampling x1, pressure oversampling x1, humidity measurement
skipped, IIR filter off, gas measurement disabled. This is a project
decision; the BME680 datasheet does not define a weather-monitoring preset
(its quick-start example is T x2 / P x16 / H x1). Any change to this
configuration must be recorded here.

The Bosch BME680 datasheet lists pressure absolute accuracy of ±0.6 hPa over
300–1100 hPa at 0–65 °C. This is a sensor specification, not a guarantee of
end-to-end system or dial accuracy. Pressure display tolerance and system
accuracy remain **TBD** until the motor scale is validated and the assembled
system is calibrated.

The sensor datasheet operating limits are -40–85 °C and 300–1100 hPa. The
supported operating environment of the complete assembly remains **TBD** until
the board, power supply, motor, and enclosure limits are confirmed.

## 5. Hardware Validation Status

A desk review (2026-12-02) reconciled the schematic
(`docs/schematics/Barometer Electronics.pdf`) against the X27, TB6612FNG, and
BME680 datasheets. The hardware-facing findings and action checklist are in
[`docs/hardware-review-findings.md`](./hardware-review-findings.md). Summary:

### 5.1 Confirmed by documents

- GPIO wiring matches the plan for SDA=21, SCL=22, AIN1=25, AIN2=26, BIN1=27,
  BIN2=14. Motor coil wiring (AO1/AO2 -> coil 1, BO1/BO2 -> coil 2) matches
  the X27 datasheet polarity convention.
- BME680: SDO grounded -> I2C address `0x76`; CSB tied high -> I2C mode;
  100 kHz is well within the supported bus speed; forced-mode single-shot
  sampling fits the 2 s schedule.
- TB6612FNG: 3.3 V logic levels and VM = 5 V are within spec; current
  capability has large margin over the X27 coil current (~17-22 mA derived
  from 230-290 ohm coils at 5 V). STBY = 0 gives Hi-Z outputs (<= 1 uA) and
  the internal pull-down keeps the driver in standby during ESP32 boot.
- The proposed four-state sequence is a valid both-coils-on full-step pattern
  per the TB6612FNG truth table, and >= 5 ms per transition is safely below
  the X27 start-stop speed limit (~250 deg/s).

### 5.2 Blocking discrepancies (must be fixed before motor bring-up)

- **HW-01 (PWMA/PWMB floating):** The schematic leaves TB6612FNG PWMA/PWMB
  unconnected; internal pull-downs force every drive state to short-brake, so
  the motor can never be driven as drawn. The schematic must tie PWMA/PWMB
  high (or to GPIOs) before any motor operation.
- **HW-02 (STBY pin mismatch) — resolved 2026-12-02:** The schematic is
  correct: STBY = **GPIO32**. The project pin plan has been updated. GPIO33
  is routed to a 3-pin header (GND/signal/+3.3 V, 4.7 kohm pull-up) reserved
  for a possible future DS18B20 1-Wire sensor and must not be used for
  anything else.

### 5.3 Still requires bench validation

- Degrees per transition of the four-state sequence. The X27 datasheet
  documents only the six-state partial-step mode (1/3 deg); 0.5 deg per
  four-state transition is a derived figure. The 600-step scale (300 deg) and
  650-step homing sweep (325 deg vs 315 deg travel) are consistent **only**
  under that derived figure and remain unapproved until measured.
- Homing direction toward the internal stop (proposed `-1`) — not derivable
  from the documents.
- Unpowered pointer retention in standby (no detent-torque figure exists;
  gear play is 0.5-1 deg).
- I2C pull-ups: the schematic has none on SDA/SCL; operation depends on
  undocumented pull-ups on the CJMCU-680 sensor module. Verify or add them.
- Minor: C4 on the VM rail is drawn as "0.1nF"; the TB6612FNG application
  diagram uses 0.1 uF — likely a typo to correct at the next schematic
  revision.

The step count, direction, pressure scale, and pointer-retention behavior in
this specification remain proposals until the above items are resolved and
the measurements recorded here.
