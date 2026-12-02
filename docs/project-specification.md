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
  homing succeeds. The proposed homing method is to drive toward the mechanical
  zero stop, establish the zero position (`960.0 hPa`), then put the driver in
  standby. The proposed count of 650 steps and direction `-1` are **not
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
Sensor oversampling and internal filtering must be configured explicitly and
documented when the BME680 driver is selected.

The Bosch BME680 datasheet lists pressure absolute accuracy of ±0.6 hPa over
300–1100 hPa at 0–65 °C. This is a sensor specification, not a guarantee of
end-to-end system or dial accuracy. Pressure display tolerance and system
accuracy remain **TBD** until the motor scale is validated and the assembled
system is calibrated.

The sensor datasheet operating limits are -40–85 °C and 300–1100 hPa. The
supported operating environment of the complete assembly remains **TBD** until
the board, power supply, motor, and enclosure limits are confirmed.

## 5. Hardware Validation Required

Before enabling motor drive, verify the schematic and datasheets for the exact
motor and driver variants, motor coil-to-H-bridge wiring, supply and logic
levels, driver input configuration, step sequence and timing, mechanical
travel, homing method, and pointer retention while the driver is in standby.
The step count, direction, pressure scale, and step interval in this
specification are proposals until that validation is recorded.
