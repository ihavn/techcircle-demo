# Developer Architecture

## Layers

The firmware follows a strict two-layer model:

```text
main/                      Application and FreeRTOS tasks
components/hal_drivers/    Hardware abstraction and driver integration
```

[main/](../main) owns pressure scaling, clamping, homing state, position
tracking and sampling. It must not include ESP32 GPIO or I2C driver headers,
use concrete GPIO numbers or know the TB6612FNG truth table.

[components/hal_drivers/](../components/hal_drivers) owns I2C bus setup,
BME680 integration, GPIO pins, TB6612FNG phases, motion ramping and standby.

The ESP-IDF component name `hal` is reserved and must not be used.

## Public interfaces

The BME680 interface exposes:

- `hal_bme680_init()`
- `hal_bme680_read_pressure()`

The stepper interface exposes:

- `hal_stepper_init()`
- `hal_stepper_step()`
- `hal_stepper_move()`
- `hal_stepper_sleep()`

Commissioning additionally uses
`hal_stepper_commissioning_move()` with an optional abort callback.
All HAL functions return `esp_err_t`.

## Application behavior

- [barometer_scaling.c](../main/barometer_scaling.c) maps 960-1040 hPa to
  0-900 transitions and clamps out-of-range pressure.
- [barometer_app.c](../main/barometer_app.c) owns homing, known-position state,
  two-step deadband, completed-transition tracking and movement failure state.
- [main.c](../main/main.c) initializes the HAL, starts fixed-rate sampling,
  and selects normal or commissioning behavior at compile time.

A failed normal move marks position unknown and inhibits further position-based
movement until successful homing. Sensor read failures do not invalidate an
otherwise known position.

## Normal motion and holding

Normal firmware homes with 1,050 counterclockwise transitions and backs off
15 clockwise transitions. It retains the final coil phase after successful
normal moves and does not energize a separate holding phase.

The HAL owns acceleration and deceleration. The application owns pressure
mapping and tracked position. The HAL reports issued/completed transitions;
completed transitions are not physical position feedback.

The commissioning environment uses the same bounded-move implementation but
enters standby on completion or abort. Serial cancellation is available during
the `home-test` and `home-300` trials, not single-step or ten-step commands.

## Fixed-rate sampling

The normal task samples every two seconds using `xTaskDelayUntil`. The schedule
is anchored to sample-start times. If processing overruns an interval, missed
scheduled samples are skipped rather than processed as catch-up reads.

No dynamic allocation or dynamic deallocation is permitted after startup.
The sampling task and its stack are statically allocated.

## Firmware environments

`platformio.ini` defines:

- `esp32dev`: normal sensor and pressure-driven firmware.
- `commissioning`: supervised serial motor commands only.

Both environments use ESP-IDF, a 1 kHz FreeRTOS tick and the ESP32 dev module
target. Commissioning does not start the sampling task or automatic homing.

## Host testing

Run all host Unity suites with:

```powershell
.\tests\host\run-tests.ps1
```

The tests compile domain logic on Windows using GCC and gcov. HAL dependencies
are replaced with fakes in `tests/host/fakes/`.

Coverage currently includes pressure scaling, application state, sensor
errors, motor failures, bounded moves and commissioning abort behavior.
Host tests validate software behavior only; they do not validate physical
movement or assembly safety.

When changing pressure mapping or step counting:

1. Update [project-specification.md](./project-specification.md).
2. Add boundary or branch tests before changing behavior.
3. Re-run the host test script.
4. Add or update the hardware acceptance record if physical behavior changes.
