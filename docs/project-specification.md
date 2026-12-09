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
  position as zero (`960.0 hPa`), then retain powered holding in normal
  operation (FR-05). The 5-degree back-off decision on 2026-12-08 replaces
  the earlier zero-at-stop decision. The
  bench-accepted sequence is 1,050 counterclockwise transitions followed by
  15 clockwise transitions, using the continuous-drive profile recorded
  below. Acceptance is based on the user's bench checks on the replacement
  motor (section 5.4); assembled-system startup, pressure response and powered
  holding are confirmed in section 5.6.
  The X27 datasheet describes a 315-degree internal stop and
  1/3-degree partial-step resolution; the existing 650-step proposal was
  derived for a different four-state sequence and is not approved for the
  commissioning sequence. Step commands alone do not verify physical motion
  or stop contact. If homing fails,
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
  The mapping is `960.0 hPa` to step `0` and `1040.0 hPa` to step
  `900`, using the bench-accepted 300-degree range:

  ```text
  target_step = clamp((int32_t)((pressure_hpa - 960.0f) * 11.25f), 0, 900)
  ```

  The integer conversion truncates toward zero, as specified by the C cast.
  This replaces the legacy 600-step proposal. Reject non-finite pressure
  readings as invalid; do not convert or move for an invalid reading.

- **FR-04 (Deadband and position tracking):**
  Move the needle only when the target differs from the known current position
  by at least 2 validated motor steps. Update the tracked position only after
  successful step operations. If a motor step fails, treat the position as
  unknown and require successful homing before resuming normal movement.
  The shared bounded-move HAL reports completed transitions so the
  application can update its count even after a partial move. A reported
  normal-move error invalidates the position and attempts standby.

- **FR-05 (Powered holding and release):**
  After successful normal homing and pressure movement, leave the final coil
  phase energized without issuing another transition. Maintain that phase
  between samples, including the deadband, sensor read errors and invalid
  pressure readings. This product decision on 2026-12-08 replaces normal
  standby-after-movement: the user reports that the stationary needle is easy
  to displace and wants powered holding for boat use immediately, rather than
  a separate bounded commissioning trial.
  Commissioning commands and `hal_stepper_step()` still enter standby after
  completion. `hal_stepper_sleep()` explicitly releases the motor and retains
  the phase for later resumption. A reported motion failure attempts standby;
  failure to create the normal sampling task also attempts standby and
  invalidates position. Log standby failures and do not claim safe
  de-energization when release fails.
  The assembled-system powered-holding, temperature/current and boat-vibration
  checks were confirmed acceptable by the user on 2026-12-09 (section 5.6).
  Numeric current, temperature and environmental limits were not supplied.
  There is no automatic thermal cutoff or position feedback.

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
end-to-end system or dial accuracy. The accepted needle positioning tolerance is +/-0.5 hPa relative to commanded
pressure; the previous unpowered-retention bench check used the same tolerance.
On the 300-degree / 80 hPa scale, this is +/-1.875 degrees. This mechanical
display tolerance does not claim +/-0.5 hPa absolute pressure accuracy.
Reference calibration will not be performed. End-to-end absolute system
accuracy therefore remains uncalibrated and is not claimed.

The sensor datasheet operating limits are -40–85 °C and 300–1100 hPa. No
additional complete-assembly electrical or environmental qualification is
planned; operating limits beyond the separately verified user acceptance remain
TBD.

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

### 5.3 Commissioning history and remaining checks

The entries below include earlier unvalidated trials. The later user-reported
acceptance in section 5.4 supersedes their pending status for motor homing,
range and retention only; no further electrical measurements are planned.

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
  `step-10` request ten. Single-step commands return to standby after about
  20 ms. Bounded moves keep the coils energized between transitions and
  enter standby at completion, abort or a reported motion error.
  The user approved extending the normal HAL with
  `hal_stepper_move(direction, steps, completed_steps)`. Both environments
  share the bounded-move implementation; commissioning adds its serial-abort
  callback wrapper and releases on success, while normal moves now retain
  their final phase (FR-05). The normal init/step/sleep functions remain available.
  Acceleration reduces the delay from 20 ticks to four over 16 transitions;
  deceleration increases it over the final 64 transitions. The slower of
  the two profiles applies where they overlap, so short moves do not reach
  cruise speed. This shortens the original 64-transition acceleration while
  preserving cruise speed and the braking profile.
  Both builds use a 1 kHz FreeRTOS tick from `sdkconfig.defaults`.
  Four ticks target roughly 100 degrees/second (nominally 83 at
  four full milliseconds per transition), with tick/scheduling overhead.
  The user reports acceptance of this continuous-drive profile in section 5.4.
  Initial alignment may cause movement beyond a single transition.
- Batch commands require supervision and shall not detect or establish home.
  The former `home-` command is not supported. No serial stop is processed
  during a batch.
- The user selected a supervised commissioning-only `home-test` trial of
  1,050 counterclockwise transitions followed by 15 clockwise transitions.
  Serial input other than CR or LF aborts the trial between transitions; line
  endings alone shall not abort. An abort or error stops the command
  processor. There is no stop or movement detection, and neither
  successful completion nor the back-off count verifies zero. These test
  counts are bench-accepted as recorded in section 5.4; normal operation
  still requires end-to-end hardware testing.
- The supervised `home-300` command performs the same homing trial and then
  900 additional clockwise transitions, nominally 300 degrees from candidate
  zero. Abort and error handling apply throughout; the range motion shall not
  start if the sweep or back-off fails. The commissioning environment does
  not run automatic startup homing or pressure-driven movement.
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
- After the serial line-ending fix on 2026-12-08, the user reported a
  completed `home-test` with visible clockwise back-off. After moving away
  with `step+10` and repeating the trial, the needle approximately matched
  the candidate-zero mark, again with visible back-off. This is a reported
  near-zero repeatability check, not validation from the full travel range
  or a measured angular tolerance. Usable dial travel remains unvalidated.
- At the earlier nominal 100 ms timing, the user reported normal clockwise
  movement to about 30 degrees after 90 transitions from candidate zero and
  about 60 degrees after 180 transitions. The full 900-transition range and
  the faster timing remain unvalidated.
- The user reported that the combined `home-300` trial worked as expected at
  the nominal 20 ms hold (three ticks at 100 Hz). No precise full-range angle
  or repeatability measurement was recorded. The next commissioning trial
  shortens the hold to nominal 10 ms (two ticks); this rate has not yet been
  tested on hardware.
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

### 5.4 User-reported motor bench acceptance (2026-12-08)

The user confirmed completion of homing repeatability checks from several
starting positions, including the 300-degree end, plus full-range measurement,
clearance from the opposite stop and unpowered pointer retention. The accepted
positioning and retention tolerance is +/-0.5 hPa.

- Homing: 1,050 counterclockwise transitions, then 15 clockwise transitions
  to the zero reference (nominal 5-degree back-off).
- Display range: 900 clockwise transitions from zero, nominally 300 degrees.
- Motion: continuous six-state drive at 1 kHz FreeRTOS tick rate, delay from
  20 ticks to four over 16 acceleration transitions, braking over the final
  64 transitions, with standby at the end of each bounded move.
- Evidence: user-reported bench pass; detailed measurement records, cycle
  counts and environmental test conditions were not supplied. This is not
  independent verification or qualification across all operating conditions.

Normal firmware now uses the shared ramped HAL, the 1,050-transition sweep
plus 15-transition back-off, and the 900-transition pressure scale. It homes
automatically after successful sensor initialization and then samples on the
fixed two-second schedule. Normal moves now retain the final powered phase
(section 5.5); reported motion or homing errors leave the position unknown
and attempt standby. The normal firmware has no serial abort.

Pressure response, powered holding, boat-vibration retention and startup
after power removal/restoration are recorded as user-confirmed acceptable
in section 5.6.
Reference calibration and additional electrical checks are intentionally
out of scope and will not be performed.
After upload with the motor isolated, a fresh startup with both supplies
present is required; completion of an unpowered homing run proves nothing
about physical needle position.

### 5.5 Powered holding for boat use (2026-12-08)

The user reports that the stationary needle is very easy to move and specifies
use on a boat. The user explicitly chose immediate normal-firmware holding
between readings instead of a supervised 60-second commissioning trial.
FR-05 supersedes the earlier normal standby-after-movement policy; section 5.4
remains a record of the earlier bench test, not marine qualification.

- Keep the exact final six-state phase energized on successful normal moves,
  including homing back-off. Do not realign to a different phase or add steps.
  Depending on phase, one or both coils remain energized.
- Keep the existing ramp, step count, scale and sampling schedule unchanged.
  Commissioning retains standby after successful commands and aborts.
- Software verification on 2026-12-08: all 42 host tests passed, with measured 100% line
  and branch coverage on `barometer_scaling.c` and `barometer_app.c`.
  Both firmware environments build successfully. Normal `esp32dev` firmware
  with powered holding was uploaded to COM8 on 2026-12-08 with flash data
  hashes verified. Upload proved firmware deployment, not hardware acceptance;
  the assembled-system acceptance below was reported separately on 2026-12-09.
- On 2026-12-09, the user reported holding current and equilibrium motor
  temperature measurements as acceptable, and confirmed needle retention
  under gentle tilt and tested vibration/heel conditions. Detailed values,
  pointer angles and environmental test conditions were not supplied.
- Supply, enclosure and motor temperature limits remain user-controlled
  operating conditions; no numeric thermal limit or cutoff is inferred.
- Holding is not position feedback and cannot guarantee retention against
  excessive disturbance, gear play or a loose needle-to-shaft attachment.
  The firmware cannot detect an externally displaced pointer or loss of motor
  power; remove all power and perform a fresh powered homing run if position
  is no longer trustworthy.

### 5.6 Assembled-system acceptance (2026-12-09)

The user confirmed that all six integrated acceptance checks completed
acceptably:

1. Automatic startup/homing and needle operation with both supplies present.
2. Pressure-driven needle movement.
3. Needle retention when the instrument was gently tilted.
4. Holding current and motor temperature measurements.
5. Needle retention under tested vibration and heel conditions.
6. Stable startup behavior after removing and restoring power.

This establishes the previously outstanding powered-holding and boat-retention
items as confirmed for the user's tested assembly and operating conditions.
It is not a numerical thermal qualification, independent marine certification
or absolute pressure accuracy certification. Detailed current, temperature,
pointer-angle and vibration values were not supplied. Reference calibration
and additional electrical checks are intentionally out of scope and will not
be performed.
