# Requirements Specification: ESP32 Analog Barometer

## 1. Purpose

The system measures ambient pressure using a Bosch BME680 sensor and displays
the reading on an analog dial driven by a bipolar stepper motor and a
TB6612FNG dual H-bridge.

The firmware uses ESP-IDF and FreeRTOS. Application logic belongs in `main/`;
hardware access belongs in `components/hal_drivers/` (the component name
`hal` is reserved by an internal ESP-IDF component and must not be used).

## 2. Functional Requirements

- **FR-01 (Startup and position reference):**
  After power-up, the firmware shall treat the needle position as unknown until
  homing succeeds. The homing method is to drive counterclockwise toward the
  mechanical zero stop, back off clockwise by 5 degrees, establish that
  position as zero (`960.0 hPa`), then put the driver in standby (product
  decision 2026-12-08, replacing the earlier zero-at-stop decision). The
  sweep count, back-off count and timing are **pending validation** against
  the exact motor variant, drive sequence, coil wiring, stop behavior and
  dial mechanics. The X27 datasheet describes a 315-degree internal stop and
  1/3-degree partial-step resolution; the existing 650-step proposal was
  derived for a different four-state sequence and is not approved for the
  commissioning sequence. Step commands alone do not verify physical motion
  or stop contact. If homing or standby fails,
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

During startup initialization, ESP-IDF may allocate resources needed by the
I2C bus and device; cleanup after an initialization failure is also permitted.
After startup, application and HAL operation must not dynamically allocate or
free memory. Recoverable sensor-driver failures must be returned and logged
rather than aborting the application.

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
BSD-3-Clause), wrapped inside `components/hal_drivers/` so that no Bosch or ESP-IDF
headers leak into the application layer. The sensor shall be configured
explicitly as follows: forced mode,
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

A desk review of the
[version 3 schematic](./schematics/Barometer%20Electronics%20ver%203.pdf) and
[netlist](./schematics/Net-list%20ver.%203) is recorded in the
[version 3 hardware review](./hardware-review-findings-ver-3.md). Earlier
revisions and their findings are historical. The netlist establishes intended
wiring, not assembled-board behavior.

### 5.1 Confirmed by documents

- The version 3 netlist matches the pin plan: SDA=21, SCL=22, AIN1=25,
  AIN2=26, BIN1=27, BIN2=14, and STBY=32. GPIO33 is reserved for the
  3-pin header with a 4.7 kohm pull-up.
- PWMA, PWMB, and driver VCC are on the 3.3 V net. The version 2 PWM
  connection to 5 V exceeded the specified input-high maximum at 3.3 V VCC;
  version 3 corrects this in the netlist.
- The schematic shows 4.7 kohm SDA/SCL pull-ups to 3.3 V and C4 as 0.1 uF.
  The user confirms the pull-ups are correct and reports that 5 V is supplied
  by a buck converter. Assembly and bus checks remain necessary.
- The netlist connects motor pins 1/2 to AO1/AO2 and 4/3 to BO1/BO2, matching
  the X27 series datasheet's coil pairs. The user reports checked wiring and
  measured coil resistances; see the bench observations below.
- The sensor-module pins SDO and CS are shown on GND and 3.3 V respectively;
  the firmware initialized the sensor at `0x76` during the initial bench test.
- The TB6612FNG truth table supports the proposed both-coils-on sequence when
  PWM and STBY are high. This does not validate its motor step angle or timing.

### 5.2 Previous schematic discrepancies

- **HW-01:** The original schematic left PWMA/PWMB unconnected; version 2
  tied them to 5 V despite 3.3 V VCC. Version 3 ties them to 3.3 V. Verify
  the assembled connections and rail voltages before energizing the driver.
- **HW-02:** STBY is mapped to GPIO32. GPIO33 remains reserved for a
  possible future DS18B20 1-Wire sensor.
- **HW-05 / HW-06:** Version 3 shows I2C pull-ups and C4 = 0.1 uF.
  Verify the fitted components and bus operation.

### 5.3 Still requires bench validation

- **Commissioning decision (2026-12-07):** A supervised, manually controlled
  motor test may be used to measure unvalidated motion parameters; those
  parameters need not already be validated before the test. For this test,
  treat the supplied X27 series datasheet as a working assumption, not proof
  of the exact motor variant. This exception does not approve the proposed
  homing sweep or pressure scale, or enable normal position-based operation.
  Keep the motor in standby except during explicitly requested test motion,
  and record observations before using them as validated parameters.
- The commissioning build uses serial commands and the X27 six-state
  sequence. `step+` and `step-` request one transition; `step+10` and
  `step-10` request ten. Each transition energizes a phase for a nominal
  100 ms before standby (plus FreeRTOS tick/scheduling overhead).
  Initial alignment may cause movement beyond a single transition. Physical
  displacement, direction, timing and stop behavior are not yet validated.
- Batch commands require supervision and shall not detect or establish home.
  The former `home-` command is not supported. No serial stop is processed
  during a batch.
- The user selected a supervised commissioning-only `home-test` trial of
  1,050 counterclockwise transitions followed by 15 clockwise transitions.
  Serial input aborts the trial between transitions; an abort or error stops
  the command processor. There is no stop or movement detection, and neither
  successful completion nor the back-off count verifies zero. These test
  counts are not approved for normal operation.
- The user reports checked wiring, 266 ohms for each motor coil, 3.3 V driver
  VCC, 5 V VM, and STBY measured at 0 V. These are reported bench observations,
  not independent verification of the full assembly or motor behavior.
- On 2026-12-07, the BME680 initialized at I2C address `0x76` and reported
  approximately 1029.2 hPa at two-second intervals. No independent pressure
  reference or bus timing measurement was recorded.
- On 2026-12-07, the user reported clockwise pointer movement during five
  supervised `step+` commands, STBY at 0 V afterward, and no abnormal
  behavior. The displacement was not measured, so step angle, travel,
  repeatability and homing remain unvalidated.
- On 2026-12-08, the user reported replacing the first motor, which had a
  broken gear, with the same model. The user reports that the replacement
  moves clockwise with `step+` and counterclockwise with `step-`, and that
  low pressure is counterclockwise. The stop position and homing method
  remain unvalidated.
- The user estimates that one `step-10` batch moved the replacement needle
  about 3 degrees, and reported that one `step+10` batch returned it
  approximately to its original mark. This observation does not validate step
  angle, travel, homing, or repeatability across the complete range.
- Degrees per transition of the four-state sequence. The X27 datasheet
  documents only the six-state partial-step mode (1/3 deg); 0.5 deg per
  four-state transition is a derived figure. The 600-step scale (300 deg) and
  650-step homing sweep (325 deg vs 315 deg travel) are consistent **only**
  under that derived figure and remain unapproved until measured.
- Homing direction toward the internal stop (proposed `-1`) — not derivable
  from the documents.
- Unpowered pointer retention in standby (no detent-torque figure exists;
  gear play is 0.5-1 deg).
- The actual motor is marked `X27 168` and `105>20*5`; its exact datasheet
  and the second marking's meaning are unknown.
- Verify the assembled supplies, PWM and STBY levels, coil current, sensor
  bus voltage and 100 kHz operation, C4 value, and decoupling placement.
  Check USB and buck-converter power interaction for the actual ESP32 board.

The step count, direction, pressure scale, and pointer-retention behavior in
this specification remain proposals until the above items are resolved and
the measurements recorded here.
