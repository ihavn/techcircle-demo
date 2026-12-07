# ESP32 Analog Barometer Implementation Plan

The repository currently contains an ESP-IDF/PlatformIO heartbeat scaffold,
requirements, hardware reviews, and source schematics. It does not yet contain
the BME680 or stepper HAL drivers, application logic, or tests.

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
- **Status:** The Unity runner and pressure-scaling tests are in place. HAL
  fakes will be added when the corresponding interfaces are implemented.

## 3. Implement BME680 HAL

- Register `components/hal/` and keep hardware-driver headers out of the
  application layer.
- Integrate the selected Bosch BME68x Sensor API and explicitly configure the
  sensor as specified. Check the chosen ESP-IDF integration against the
  project's allocation and error-handling requirements.
- Implement initialization and pressure reads with explicit error reporting.
- **Status:** Pending. The project instruction requiring `ESP_ERROR_CHECK` for
  every ESP-IDF driver call conflicts with the specification's recoverable
  sensor errors; reconcile that requirement before implementing the HAL.

## 4. Implement application logic

- Add testable pressure validation, scaling, clamping, deadband, movement, and
  position-validity logic through the HAL interfaces.
- Test boundary values, non-finite readings, read failures, motor failures,
  position tracking, and standby errors with host fakes.
- Keep the proposed scale and motor counts disabled for physical operation
  until validated.
- **Status:** Pressure scaling and its host tests are implemented, but are not
  connected to the heartbeat application or any motor control.

## 5. Integrate startup and sampling

- Implement the fixed two-second sampling schedule, including read failures
  and skipped intervals after overruns.
- Keep normal motor movement disabled until successful validated homing is
  available. Handle initialization and standby failures explicitly.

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
