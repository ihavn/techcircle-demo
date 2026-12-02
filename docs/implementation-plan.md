# ESP32 Analog Barometer Implementation Plan

## Problem and approach

The repository currently has an ESP-IDF/PlatformIO heartbeat scaffold, project
instructions, datasheets, a schematic, and a requirements specification. It
does not yet contain BME680 or stepper HAL drivers, application logic, or tests.
The specification now selects raw local station pressure and no
application-level filtering. System accuracy, display tolerance, sensor
configuration, complete-assembly operating limits, and key motor parameters
still need resolution.

Implement the complete barometer in stages: resolve remaining product
requirements and validate hardware assumptions first; build the HAL and
application layers against those decisions; verify behavior with host Unity
tests and coverage; then perform bench and integrated hardware validation. Do
not energize the stepper using unvalidated sequence, homing, timing, or travel
assumptions.

## Todos

1. **Resolve remaining requirements and hardware assumptions**
   - Define system pressure accuracy and display tolerance, explicitly choose
     BME680 oversampling/internal filtering, and establish the supported
     operating conditions of the assembled device.
   - Reconcile the schematic's X27.168 and TB6612FNG wiring with their
     datasheets. Confirm the selected motor drive sequence, meaning of a step,
     direction, safe timing, mechanical range, homing/back-off, supply and
     logic compatibility, and whether the pointer holds position in standby.
   - Update `docs/project-specification.md` with confirmed values and keep
     unverified motor parameters blocked from hardware use.

2. **Implement hardware abstraction drivers**
   - Add `components/hal/` component registration and public headers without
     ESP-IDF hardware headers.
   - Select and document an ESP-IDF-compatible BME680 driver that meets the
     project's static-allocation requirements; implement initialization and
     pressure reads using explicitly configured sensor settings.
   - Implement the TB6612FNG stepper driver only from validated wiring and
     sequence. Keep GPIO assignments and motor timing inside the HAL.
   - Return and handle `esp_err_t` failures; avoid post-startup dynamic
     allocation.

3. **Implement application/domain logic**
   - Replace the heartbeat-only application with testable pressure validation,
     scaling, clamping, deadband, movement, and position-validity logic.
   - Keep application code independent of GPIO and ESP-IDF hardware-driver
     headers; use only the HAL interfaces.
   - Make sensor, step, homing, and standby errors follow the specification.

4. **Integrate startup and sampling task**
   - Initialize sensor and motor safely, then permit normal updates only after
     successful homing.
   - Sample on the specified fixed two-second schedule, skip missed intervals
     instead of catching up, and preserve the schedule after sensor errors.
   - Ensure movement is followed by standby and that failures do not leave
     software claiming a known position when it is uncertain.

5. **Add and run host unit tests**
   - Add Unity tests in a host-test layout using mocks that match the actual HAL
     signatures; test behavior through public interfaces.
   - Cover scaling boundaries, invalid readings, deadband, position tracking,
     and failure paths according to the confirmed specification.
   - Run tests with Windows GCC and measure line and branch coverage. Report
     actual coverage against the >85% goal; do not treat it as achieved until
     measured.

6. **Build and validate on hardware**
   - Run `pio run` and fix target build issues.
   - With the actual board and safe test setup, validate BME680 reads, motor
     phase sequence and direction, step timing, homing, safe dial travel,
     standby pointer retention, and end-to-end pressure-to-dial response.
   - Record the tested hardware/configuration and results in the specification
     or README. Do not claim physical validation based on compilation or host
     tests alone.

## Notes and constraints

- Keep ESP-IDF with PlatformIO as the project toolchain.
- `docs/project-specification.md` is the requirements source of truth;
  remaining `TBD` and `pending validation` items block dependent implementation,
  not permission to guess.
- The X27 datasheet reports 315 degrees of travel and 1/3-degree partial-step
  resolution. The proposed 650-step homing and 600-step scale therefore need
  explicit reconciliation with the actual drive sequence and dial mechanics.
- The hardware-validation phase requires access to the actual assembly.
  Firmware build success does not establish electrical or mechanical safety.
