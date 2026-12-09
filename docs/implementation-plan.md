# ESP32 Analog Barometer Implementation Plan

The repository contains an ESP-IDF/PlatformIO barometer application, BME680
HAL, host tests, hardware reviews, and source schematics. Motor bench checks
and assembled-system acceptance are reported passed. Reference calibration
and additional electrical checks are intentionally out of scope.

Work in the stages below. The [project specification](./project-specification.md)
is the requirements source of truth. Values marked TBD or pending validation
must not be treated as confirmed or used for normal hardware operation. A
supervised commissioning test may evaluate unvalidated motor behavior as
described in the specification; host tests alone do not validate movement.

## 1. Reconcile documentation

- Keep the version 3 schematic, netlist, review, and specification consistent.
- Record confirmed decisions separately from measurements still needed.
- **Status:** Version 3 review and source files are recorded. Initial sensor
  and motor bench observations are in the specification. Reference calibration
  and further electrical measurements are not planned.

## 2. Set up host testing

- Set up Unity and host-side HAL fakes using the actual public interfaces.
- Add focused tests alongside each implemented behavior; run them with Windows
  GCC and measure line and branch coverage.
- **Status:** The Unity runner builds and runs the scaling, application, and
  commissioning HAL suites. Host fakes of `hal_bme680.h`, `hal_stepper.h`,
  GPIO, and FreeRTOS live in `tests/host/fakes/`.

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
  silently shadows the project component. On 2026-12-07 it initialized on the
  connected ESP32 and reported approximately 1029.2 hPa at two-second
  intervals. Absolute accuracy is uncalibrated, and further assembled-bus
  checks are intentionally out of scope.

## 4. Implement application logic

- Add testable pressure validation, scaling, clamping, deadband, movement, and
  position-validity logic through the HAL interfaces.
- Test boundary values, non-finite readings, read failures, motor failures,
  position tracking, and standby errors with host fakes.
- Keep the proposed scale and motor counts disabled for physical operation
  until validated.
- **Status:** `main/barometer_app.c` implements the bench-accepted 1,050-step
  sweep, 15-step back-off, deadband, bounded movement, position tracking and
  error handling against `hal_bme680.h`/`hal_stepper.h`. Scaling uses
  0-900 transitions for 960-1040 hPa. Host tests
  cover read failures, non-finite readings, deadband boundaries, step and
  standby failures, and position invalidation; measured coverage is 100%
  line and branch on `barometer_scaling.c` and `barometer_app.c`. The
  shared `hal_stepper.c` implements continuous ramped moves in both builds;
  commissioning remains serial-command-only.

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
  Normal firmware now enables the bench-accepted motor driver and homes
  automatically after sensor initialization. Motor failures still allow
  sampling with position-based movement inhibited. Firmware does not
  guarantee STBY is low during reset or power-up.

## 6. Prepare controlled motor commissioning

- Implement a supervised, manually controlled bench-test approach to measure
  unvalidated motor behavior. Keep normal startup homing and pressure-based
  movement disabled, and keep GPIO assignments and motor timing inside the HAL.
- Verify assembled wiring, supplies, logic levels, motor coil pairs and
  resistance before attempting motion. Do not use the proposed homing sweep or
  scale on hardware before validation.
- The separate `commissioning` PlatformIO environment accepts `step+` and
  `step-` for single transitions and `step+10` and `step-10` for supervised
  ten-transition batches; it never starts automatic homing. An approved
  shared bounded-move HAL holds the coils between
  transitions and ramps the delay from 20 ticks toward four over 16
  transitions, braking over the final 64 before entering standby.
  Both builds use a 1 kHz tick. The user reports bench acceptance of this
  continuous-drive profile.
  Initial alignment can move the pointer by more than one transition.
- The supervised `home-test` trial requests 1,050 counterclockwise and 15
  clockwise transitions; it accepts serial abort between transitions but
  cannot detect the stop or establish a validated zero. It was built and
  uploaded on 2026-12-08. After the serial line-ending fix, the user observed
  clockwise back-off and an approximate return to a candidate-zero mark after
  moving away with `step+10` and repeating the trial. The user subsequently
  confirmed full-range homing repeatability, range and retention checks
  against a +/-0.5 hPa display tolerance (specification section 5.4).
- `home-300` combines the homing trial with another 900 clockwise
  transitions (nominal 300 degrees), with serial abort throughout. At the
  earlier nominal 100 ms timing, the user observed about 30 degrees after
  90 transitions and 60 degrees after 180. The user reports that the combined
  trial with the final faster profile passed. Detailed measurement records
  and environmental conditions were not supplied.
- **Status:** The user replaced a motor with a broken gear and reports that
  the replacement moves clockwise with `step+` and counterclockwise with
  `step-`. Motor bench and assembled-system acceptance are reported passed;
  further electrical checks are intentionally out of scope.

## 7. Validate motor behavior

- Measure direction, degrees per transition, safe timing, usable travel,
  homing direction and count, and zero repeatability.
- Define the display tolerance and check pointer retention in standby.
- **Status:** User reports homing repeatability from several positions,
  including the far end, the 300-degree / 900-transition range, opposite-stop
  clearance and unpowered retention checks passed. Accepted mechanical
  display tolerance: +/-0.5 hPa (+/-1.875 degrees). This is not an absolute
  sensor-accuracy claim. See specification section 5.4 for scope and limits.
- Motor markings and reported supply measurements are recorded in the
  specification. Detailed board revision and environmental measurement
  records were not supplied; further electrical checks and complete-assembly
  operating limits are out of scope. See sections 5.4-5.6 for accepted
  tolerance and reported assembled-system results.

## 8. Enable and verify integration

- Use only validated motor parameters; require successful homing before
  normal position-based movement.
- **Status:** Normal firmware now uses the bench-accepted sweep, back-off
  and 900-step scale through the shared ramped HAL. Completed-transition
  reporting preserves partial counts; normal-move errors invalidate position
  and attempt standby. The 2026-12-09 assembled-system acceptance covers
  startup/homing, pressure response, tilt and vibration retention, holding
  current and temperature, and startup after power restoration. Normal firmware
  moves automatically at startup.
- Run the host tests and report measured line and branch coverage against the
  >85% goal. Build the target with PlatformIO.
- **Software validation (2026-12-08):** All 42 host tests passed. Measured line
  and branch coverage is 100% on `barometer_scaling.c` and `barometer_app.c`.
  Both `esp32dev` and `commissioning` build successfully with a 1 kHz tick.
  At that time, PlatformIO's 4 MB board setting conflicted with the 2 MB
  ESP-IDF configuration. On 2026-12-09 ESPConnect reported 4 MB flash and the
  ESP-IDF configuration was updated to match.
- **Software validation (2026-12-09):** All 47 host tests pass, including GPIO
  failure and I2C cleanup retry cases. Application and scaling line and branch
  coverage remain 100%.
- **Assembled-system status:** The 2026-12-09 user-reported acceptance covers
  startup/homing, pressure-driven motion, tilt retention, tested boat
  vibration/heel retention, holding current/temperature and startup after
  power restoration. Detailed measurements, reference calibration and
  independent marine or thermal qualification remain out of scope.

## 9. Powered holding for boat use

- **Decision (2026-12-08):** The user selected immediate normal-firmware
  holding rather than a bounded commissioning trial. Successful normal moves
  retain the exact final phase between readings, without additional steps.
  Read errors, invalid readings and the deadband do not release that phase.
- Commissioning commands and explicit sleep still release the motor. Reported
  motion failures attempt standby and invalidate position. A sampling-task
  creation failure also attempts standby and invalidates position.
- Host tests cover retained phase, consecutive moves without standby,
  explicit release and phase-preserving resume, alongside existing
  commissioning release/abort and application error-path tests.
- **Deployment (2026-12-08):** Normal `esp32dev` firmware with powered holding
  was uploaded to COM8 successfully, with flash data hashes verified.
  Successful upload was not hardware acceptance.
- **Assembled-system acceptance (2026-12-09):** Startup/homing, pressure
  response, gentle tilt retention, holding current/temperature and tested
  vibration/heel retention were confirmed acceptable by the user. Startup
  after power removal/restoration was also confirmed stable.
- Detailed current, temperature, pointer-angle and vibration values were not
  supplied. No numeric thermal limit or cutoff is established. Absolute
  system accuracy is uncalibrated, and further electrical checks are not
  planned.
