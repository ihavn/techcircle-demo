---
name: tb6612fng-stepper-barometer-scaling
description: Domain knowledge and recipe for driving a bipolar stepper motor via TB6612FNG as an analog barometer needle from BME680 pressure readings, split into HAL and application layers.
---

# Skill: TB6612FNG Stepper Motor & Barometer Scaling

Always follow this division of responsibility between the HAL and the application layer:

The schematic identifies an X27.168 motor. The X27 datasheet describes a
six-position partial-step sequence with 1/3-degree resolution (pages 1 and 6).
The user reports bench acceptance of the six-state continuous drive, homing,
300-degree range and unpowered retention at +/-0.5 hPa mechanical display
tolerance. See `docs/project-specification.md`, section 5.4. This does not
establish absolute pressure accuracy or qualify all operating conditions.
The earlier four-state sequence, 650-step sweep and 600-step scale are obsolete.
Normal firmware integration still requires assembled-system verification.
The later boat-use decision requires powered holding in normal firmware
(specification section 5.5). Continuous holding temperature/current and marine
retention remain unvalidated; earlier bench acceptance does not establish them.

## 1. HAL Layer (`hal_stepper.c`) – Hardware & Step Sequence Only
The HAL layer has **no knowledge** of hPa or the barometer dial—only steps and GPIO pins.

- Coil polarities in order: `(+, +), (+, 0), (0, -), (-, -), (-, 0), (0, +)`.
  The bench wiring gives clockwise motion for `+1`, counterclockwise for `-1`.
- The approved `hal_stepper_move(direction, steps, completed_steps)` extension
  performs a bounded move and retains the exact final powered phase on
  success, including between moves. A reported motion failure attempts
  standby. All public HAL functions
  return `esp_err_t`. The output counts issued transitions, not sensed motion.
- Ramp delay: 20 ticks down to four over 16 transitions, braking over the
  final 64. Use the slower profile where they overlap. Both builds require a
  1 kHz FreeRTOS tick from `sdkconfig.defaults`. Timing remains inside the HAL.
- `hal_stepper_step(int8_t dir)` executes one transition, waits about 20 ms,
  then sleeps. Set valid coil inputs before first enabling STBY; retain phase
  across sleep. Commissioning uses a separate abort-callback move wrapper.
- `hal_stepper_sleep()`: Set `STBY` (GPIO 32) and `AIN1/2` and `BIN1/2` to
  `0` to release the motor explicitly, not between normal readings.
  Commissioning moves still attempt standby on success, abort and error.

## 2. Application Layer (`barometer_app.c`) – Domain Logic Only
The application layer calls only `hal_stepper.h` and `hal_bme680.h`.

- **Startup Homing (`barometer_app_home()`):** Request 1,050 CCW transitions,
  then 15 CW transitions (nominal 5-degree back-off). Set `current_step = 0`
  only after both bounded moves succeed, retaining powered holding. This is open-loop homing;
  software cannot detect lost steps, stop contact or absent motor power.
- **Barometer Scaling (hPa -> Steps):**
  - **Scale Range:** `960.0 hPa` (Step `0` / Storm) to `1040.0 hPa` (Step `900` / High Pressure).
  - **Formula:** `target_step = (int32_t)((pressure_hpa - 960.0f) * 11.25f)`
  - **Clamping:** Reject non-finite readings and clamp the pressure to
    `[960.0, 1040.0]` before converting to an integer.
- **Deadband & Movement:** Move only if `abs(target_step - current_step) >= 2`.
  Call `hal_stepper_move()` with the whole move length so the HAL can brake;
  it owns powered holding and error standby cleanup. Skipped/invalid sensor
  readings and the deadband leave the holding phase unchanged.
- **Errors and position:** On a sensor read error, report the error and do not
  calculate or command a new position. Update `current_step` only for successful
  transitions reported by the HAL. An incomplete move or failed homing leaves
  position unknown until re-homed. Log standby cleanup failures separately
  without replacing the primary motion error.
  Do not claim safe de-energization after a standby error.
