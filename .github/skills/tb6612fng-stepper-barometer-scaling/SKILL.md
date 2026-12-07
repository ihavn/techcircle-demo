---
name: tb6612fng-stepper-barometer-scaling
description: Domain knowledge and recipe for driving a bipolar stepper motor via TB6612FNG as an analog barometer needle from BME680 pressure readings, split into HAL and application layers.
---

# Skill: TB6612FNG Stepper Motor & Barometer Scaling

Always follow this division of responsibility between the HAL and the application layer:

The schematic identifies an X27.168 motor. The X27 datasheet describes a
six-position partial-step sequence with 1/3-degree resolution (pages 1 and 6).
The four-state sequence and step counts below are design proposals, not
validated X27 operating parameters. A supervised, manually controlled
commissioning test may evaluate unvalidated motion parameters using the X27
series datasheet as a working assumption. Verify wiring and supplies before
the test and record observations; do not treat assumed behavior as validated.
Normal homing and pressure-based movement still require validation. Do not
equate these four-state transitions with the datasheet's partial steps without
validation.

## 1. HAL Layer (`hal_stepper.c`) – Hardware & Step Sequence Only
The HAL layer has **no knowledge** of hPa or the barometer dial—only steps and GPIO pins.

- **Proposed four-state sequence (TB6612FNG):**

  | Step | AIN1 (GPIO 25) | AIN2 (GPIO 26) | BIN1 (GPIO 27) | BIN2 (GPIO 14) |
  | :--- | :---: | :---: | :---: | :---: |
  | **0** | 1 | 0 | 1 | 0 |
  | **1** | 0 | 1 | 1 | 0 |
  | **2** | 0 | 1 | 0 | 1 |
  | **3** | 1 | 0 | 0 | 1 |

- `hal_stepper_step(int8_t dir)`: For normal operation, after validating the sequence, execute one
  transition in direction `+1` or `-1` and wait at least `5 ms` before the
  next transition. Set valid coil inputs before enabling `STBY` (GPIO 32).
  Retain the sequence phase across sleep and resume. Check the actual FreeRTOS
  tick rate: at the current 100 Hz, `pdMS_TO_TICKS(5)` is zero. A delay of two
  ticks provides at least one full tick of margin even when called just before
  a tick; re-evaluate the timing if the tick rate changes.
- `hal_stepper_sleep()`: Set `STBY` (GPIO 32) and `AIN1/2` and `BIN1/2` to
  `0` to de-energize the motor between readings. This removes powered holding
  torque; verify that the pointer remains in position without it.

## 2. Application Layer (`barometer_app.c`) – Domain Logic Only
The application layer calls only `hal_stepper.h` and `hal_bme680.h`.

- **Startup Homing (`barometer_home()`):** The proposed 650 negative steps
  against the stop and setting `current_step = 0` require hardware validation
  before use. The X27 datasheet specifies 315 degrees of travel with an internal
  stop (page 10) and describes reaching the stop and returning 5 degrees during
  a test zeroing procedure (page 13). Confirm the motor variant, sequence step
  angle, safe speed, stop direction, back-off and dial zero. Do not mark the
  position as known after a failed or unverified homing operation.
- **Barometer Scaling (hPa -> Steps):**
  - **Scale Range:** `960.0 hPa` (Step `0` / Storm) to `1040.0 hPa` (Step `600` / High Pressure).
  - **Formula:** `target_step = (int32_t)((pressure_hpa - 960.0f) * (600.0f / 80.0f))`
  - **Clamping:** Reject non-finite readings and clamp the pressure to
    `[960.0, 1040.0]` before converting to an integer. The proposed `[0, 600]`
    range does not by itself prove the needle will stay within the physical
    stops; validate it against the actual step angle, homing and dial travel.
- **Deadband & Movement:** Move the needle only if `abs(target_step - current_step) >= 2`. Step the required number of times via `hal_stepper_step()`, and **always** end the movement with a call to `hal_stepper_sleep()`.
- **Errors and position:** On a sensor read error, report the error and do not
  calculate or command a new position. Update `current_step` only for successful
  steps. If a step or homing operation fails, stop movement, attempt sleep,
  report both errors if applicable, and treat the position as unknown until
  successfully re-homed. Also report sleep failures; do not claim the motor is
  safely de-energized when sleep fails.
