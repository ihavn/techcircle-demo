# ESP32 Analog Barometer Implementation Plan

The repository currently contains an ESP-IDF/PlatformIO heartbeat scaffold,
requirements, hardware reviews, source schematics, and host-tested pressure
scaling. It does not yet contain the BME680 or stepper HAL drivers or the
integrated barometer application.

Work in the stages below. The [project specification](./project-specification.md)
is the requirements source of truth. Values marked TBD or pending validation
must not be guessed or enabled on hardware. Host tests can exercise proposed
motor values with fakes, but do not validate physical movement.

## 1. Reconcile documentation

- Keep the version 3 schematic, netlist, review, and specification consistent.
- Record confirmed decisions separately from measurements still needed.
- **Status:** Version 3 review and source files are recorded; bench results
  remain outstanding.

## 2. Set up host testing

- Set up Unity and host-side HAL fakes using the actual public interfaces.
- Add focused tests alongside each implemented behavior; run them with Windows
  GCC and measure line and branch coverage.
- **Status:** The Unity runner builds and runs both host suites. Host fakes
  of `hal_bme680.h` and `hal_stepper.h` live in `tests/host/fakes/` together
  with minimal `esp_err.h`/`esp_log.h` stubs.

## 3. Implement BME680 HAL

- Register `components/hal_drivers/` (the name `hal` is reserved by an
  internal ESP-IDF component) and keep hardware-driver headers out of the
  application layer.
- Integrate the selected Bosch BME68x Sensor API and explicitly configure the
  sensor as specified. Check the chosen ESP-IDF integration against the
  project's allocation and error-handling requirements.
- Implement initialization and pressure reads with explicit error reporting.
- **Status:** Done. The Bosch BME68x Sensor API (BSD-3-Clause) is vendored in
  `components/hal_drivers/bme68x/` and wrapped by `hal_bme680.c` using the
  ESP-IDF `i2c_master` driver (I2C0, 100 kHz, address 0x76). The sensor is
  configured per the specification (forced mode, T x1, P x1, humidity
  skipped, filter off, gas disabled). Recoverable sensor errors are returned
  and logged. The component directory was renamed from `hal` to
  `hal_drivers` because ESP-IDF reserves the component name `hal` and
  silently shadows the project component. Compiles with `pio run`; not yet
  exercised on hardware.

## 4. Implement application logic

- Add testable pressure validation, scaling, clamping, deadband, movement, and
  position-validity logic through the HAL interfaces.
- Test boundary values, non-finite readings, read failures, motor failures,
  position tracking, and standby errors with host fakes.
- Keep the proposed scale and motor counts disabled for physical operation
  until validated.
- **Status:** Done. `main/barometer_app.c` implements homing, deadband,
  movement, position tracking, and the FR-01/FR-04/FR-05 and ER-01/ER-02/
  ER-03 error behavior against `hal_bme680.h`/`hal_stepper.h`. Host tests
  cover read failures, non-finite readings, deadband boundaries, step and
  standby failures, and position invalidation; measured coverage is 100%
  line and branch on `barometer_scaling.c` and `barometer_app.c`. The
  on-target `hal_stepper.c` is a safe placeholder that touches no GPIO and
  reports the driver as unavailable until motor commissioning (stage 6), so
  physical movement remains disabled.

## 5. Integrate startup and sampling

- Implement the fixed two-second sampling schedule, including read failures
  and skipped intervals after overruns.
- Keep normal motor movement disabled until successful validated homing is
  available. Handle initialization and standby failures explicitly.
- **Status:** Done. `main/main.c` initializes the sensor (no sampling starts
  on failure, ER-01), attempts stepper init and homing (failures leave the
  position unknown and movement inhibited, ER-02), and runs a dedicated
  statically allocated sampling task on a fixed two-second schedule using
  `xTaskDelayUntil`, skipping missed intervals after an overrun (FR-02).
  With the non-commissioned stepper placeholder, homing fails safely, so the
  needle never moves while pressure sampling and logging run normally.

## 6. Prepare controlled motor commissioning

- Implement the TB6612FNG HAL and a controlled bench-test approach only after
  the required wiring and test behavior are established. Keep GPIO assignments
  and motor timing inside the HAL.
- Verify assembled wiring, supplies, logic levels, motor coil pairs and
  resistance before attempting motion. Do not use the proposed homing sweep or
  scale on hardware before validation.

## 7. Validate motor behavior

- Measure direction, degrees per transition, safe timing, usable travel,
  homing direction and count, and zero repeatability.
- Define the display tolerance and check pointer retention in standby.
- Record board revision, motor markings, supply conditions, measurements, and
  pass/fail results in the specification. Resolve complete-assembly operating
  conditions and system accuracy.

## 8. Enable and verify integration

- Use only validated motor parameters; require successful homing before
  normal position-based movement.
- Run the host tests and report measured line and branch coverage against the
  >85% goal. Build the target with PlatformIO.
- Validate the assembled sensor and motor together, including error handling
  and the end-to-end pressure-to-dial response. A successful build or host
  test does not constitute hardware validation.
