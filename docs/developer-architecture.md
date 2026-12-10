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

## Module diagram

This class-style diagram represents C modules and their dependencies, not
actual C++ classes. Normal and commissioning firmware select different
execution paths in `main.c`.

```mermaid
classDiagram
    class Main {
        +app_main()
        -barometer_sampling_task()
    }
    class BarometerApp {
        +barometer_app_reset()
        +barometer_app_home()
        +barometer_app_process_sample()
        +barometer_app_position_known()
        +barometer_app_current_step()
    }
    class BarometerScaling {
        +barometer_pressure_to_step()
    }
    class BME680HAL {
        +hal_bme680_init()
        +hal_bme680_read_pressure()
    }
    class StepperHAL {
        +hal_stepper_init()
        +hal_stepper_step()
        +hal_stepper_move()
        +hal_stepper_sleep()
    }
    class CommissioningHAL {
        +hal_stepper_commissioning_move()
    }
    class BoschBME68xDriver
    class ESPIDF_I2C
    class ESPIDF_GPIO
    class FreeRTOS
    class BME680
    class TB6612FNG
    class StepperMotor

    Main ..> BarometerApp : normal operation
    Main ..> BME680HAL : normal initialization
    Main ..> StepperHAL : initialization
    Main ..> CommissioningHAL : commissioning
    Main ..> FreeRTOS : task and scheduling
    BarometerApp ..> BarometerScaling : converts pressure
    BarometerApp ..> BME680HAL : reads pressure
    BarometerApp ..> StepperHAL : commands motion
    CommissioningHAL ..> StepperHAL : shared motion logic
    BME680HAL ..> BoschBME68xDriver : sensor integration
    BME680HAL ..> ESPIDF_I2C : bus access
    ESPIDF_I2C ..> BME680 : I2C
    StepperHAL ..> ESPIDF_GPIO : output control
    ESPIDF_GPIO ..> TB6612FNG : control signals
    TB6612FNG ..> StepperMotor : drives coils
```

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

## Normal startup and homing sequence

```mermaid
sequenceDiagram
    participant Main as app_main
    participant Sensor as BME680 HAL
    participant App as Barometer app
    participant Motor as Stepper HAL
    participant Task as Sampling task

    Main->>Sensor: hal_bme680_init()
    alt Sensor initialization fails
        Sensor-->>Main: Error
        Note over Main: Log error and do not start sampling
    else Sensor initialization succeeds
        Sensor-->>Main: ESP_OK
        Main->>App: barometer_app_reset()
        Note over App: Position unknown
        Main->>Motor: hal_stepper_init()
        alt Stepper initialization succeeds
            Motor-->>Main: ESP_OK
            Main->>App: barometer_app_home()
            App->>Motor: Move 1050 CCW transitions
            alt Sweep succeeds
                Motor-->>App: ESP_OK
                App->>Motor: Move 15 CW transitions
                alt Back-off succeeds
                    Motor-->>App: ESP_OK
                    Note over App,Motor: Set position to zero and hold final phase
                else Back-off fails
                    Motor-->>App: Error
                    Note over App: Position remains unknown
                end
            else Sweep fails
                Motor-->>App: Error
                Note over App: Position remains unknown
            end
            App-->>Main: Homing result
        else Stepper initialization fails
            Motor-->>Main: Error
            Note over Main,App: Log error and leave position unknown
        end
        Main->>Task: Create static sampling task
        alt Task creation fails
            Main->>Motor: Attempt standby
            Main->>App: Reset position
        end
    end
```

Homing is open-loop: successful transitions do not verify physical movement or
stop contact. A reported motion failure attempts standby.

## Normal sampling sequence

```mermaid
sequenceDiagram
    participant Task as Sampling task
    participant App as Barometer app
    participant Sensor as BME680 HAL
    participant Scale as Pressure scaling
    participant Motor as Stepper HAL

    loop Scheduled sampling
        Task->>App: barometer_app_process_sample()
        App->>Sensor: Read pressure
        alt Sensor read fails
            Sensor-->>App: Error
            Note over App: Keep position with no movement
        else Sensor read succeeds
            Sensor-->>App: Pressure in hPa
            App->>Scale: Convert pressure to target step
            alt Non-finite pressure
                Scale-->>App: Invalid argument
                Note over App: Reject sample with no movement
            else Valid pressure
                Scale-->>App: Clamped target step
                alt Position unknown
                    Note over App: Inhibit movement
                else Difference is less than 2 transitions
                    Note over App,Motor: No movement and retain holding state
                else Movement required
                    App->>Motor: Move direction and transition count
                    Motor-->>App: Result and completed transitions
                    Note over App: Update tracked position by completed transitions
                    alt Move succeeds
                        Note over Motor: Hold final coil phase
                    else Move fails
                        Note over App,Motor: Position unknown and standby attempted
                    end
                end
            end
        end
        App-->>Task: Result
        Note over Task: Wait for next 2-second slot and skip missed slots
    end
```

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
