# TechCircle Copilot ESP32 Demo

A small ESP32 firmware project to use as a starting point for demonstrating
GitHub Copilot in embedded development.

The normal firmware reads the BME680 pressure sensor. Motor movement remains
disabled until commissioning and homing are validated.

## Hardware and framework

- Target: generic ESP32 Dev Module (`esp32dev` in PlatformIO)
- Framework: ESP-IDF v5.x with FreeRTOS (C)
- Build tool: PlatformIO, using the pinned Espressif 32 platform version in
  `platformio.ini`
- Serial speed: 115200 baud

If your board differs, update the `board` setting in `platformio.ini` before
building or uploading.

## Build and run

Install PlatformIO, then build with:

```text
pio run
```

To run it on a connected ESP32:

```text
pio run -t upload
pio device monitor
```

The monitor should show pressure readings every two seconds and a message that
the motor driver is not commissioned. Application code lives in `main/` and
hardware access in `components/hal_drivers/`.

## Motor commissioning

The separate `commissioning` environment is for supervised testing only:

```powershell
pio run -e commissioning -t upload
pio device monitor -p COM8 -b 115200
```

Isolate the motor or motor supply during upload. The firmware cannot guarantee
STBY is low during reset or power-up; use a verified hardware interlock to
hold STBY low before reconnecting the motor with power off. Check STBY after
power-up. Serial commands `step+` and `step-`, followed by Enter, select a
single phase and return to standby after about 20 ms.
Commands `step+10` and `step-10` perform ten transitions in the selected
direction, keeping the coils energized between transitions and returning to
standby after the batch. The commissioning-only bounded-move HAL ramps from
a 20-tick delay toward a four-tick cruise delay over 16 transitions and slows
over the final 64 transitions; short moves use only part of the ramp.
The commissioning build uses a
1 kHz FreeRTOS tick; the normal build remains at 100 Hz. Cruise is roughly
100 degrees/second (nominally 83 with four full milliseconds per transition),
subject to tick phase, scheduling and actual motor movement. Bench acceptance
is recorded below. Send
one command at a time and wait for `Command completed` before sending another.
There is no stop detection or serial stop during a batch: observe the pointer
and disconnect motor power if movement or noise becomes abnormal. The former
`home-` sweep is not supported. These commands do not establish home or enable
normal pressure-based movement.
`home-test` is a supervised trial: it requests 1,050 counterclockwise
transitions followed by 15 clockwise transitions. `home-300` runs that same
trial, then requests another 900 clockwise transitions (nominally 300 degrees
from the candidate zero). Always supervise the full sequence. Neither command detects the
stop or verifies zero. Send `x` to abort between transitions; any character other than
CR or LF aborts, and line endings are ignored during the trial. An abort leaves
the command processor stopped until reset; disconnect motor power for an
immediate stop.
Isolate the motor during any reset or upload, as described above. Bench
acceptance of these counts and the back-off does not add physical feedback.
Initial alignment can move the pointer by more than one transition; monitor
it and stop if behavior is unexpected. The user reports that motor homing,
range, final motion profile and unpowered retention passed bench checks at
a +/-0.5 hPa mechanical display tolerance; see specification section 5.4.
Normal firmware integration is still outstanding. The normal environment
remains the default with motor movement disabled.

## Host tests

With Windows GCC, gcov, and PlatformIO's installed ESP-IDF Unity source:

```powershell
.\tests\host\run-tests.ps1
```

Pass `-UnityDir` to use another Unity source directory. Build and coverage
outputs are stored under `.pio\host-tests`. These tests use fakes and do not
validate physical motor movement.
