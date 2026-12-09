# TechCircle Copilot ESP32 Demo

A small ESP32 firmware project to use as a starting point for demonstrating
GitHub Copilot in embedded development.

The normal firmware homes the needle on startup, reads the BME680 pressure
sensor and moves the needle using the bench-accepted drive profile.
Normal firmware keeps the final coil phase powered between readings to
provide holding torque for boat use.
Integrated pressure-driven operation was accepted on the user's assembled
system; see the specification for the scope and limitations.

## Hardware and framework

- Target: generic ESP32 Dev Module (`esp32dev` in PlatformIO)
- Framework: ESP-IDF v5.x with FreeRTOS (C)
- Build tool: PlatformIO, using the pinned Espressif 32 platform version in
  `platformio.ini`
- Serial speed: 115200 baud
- Flash configuration: 4 MB, matching the reported ESP32-DevKitC V4

If your board differs, update the `board` setting in `platformio.ini` before
building or uploading. The 4 MB ESP-IDF default is set in `sdkconfig.defaults`;
existing per-environment `sdkconfig` files may need to be updated separately.

## Build and run

Install PlatformIO, then build with:

```text
pio run
```

On this Windows environment, use the PlatformIO virtual environment directly:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" -m platformio run
```

To run it on a connected ESP32:

**Normal firmware moves automatically after startup; it does not wait for a
serial command and has no serial abort.** Isolate the motor or motor supply
during upload and use verified hardware to keep STBY low during reset.
After upload, turn off all supplies before reconnecting the motor. Perform a
fresh startup with both controller and motor supplies present so homing can
actually move the needle. Do not rely on a homing run while the motor supply
was disconnected. Supervise the first integrated run; disconnect motor power
for an immediate stop.

```text
pio run -t upload
pio device monitor
```

After sensor initialization, the firmware commands 1,050 CCW transitions,
then 15 CW transitions to establish zero at 960 hPa. The monitor should show
pressure readings on a two-second schedule. A move uses the 0-900 transition
range for 960-1040 hPa, with a two-transition deadband and powered holding
afterward. Skipped/invalid sensor readings leave that holding phase unchanged.
Missed sampling intervals are skipped if a long move overruns the schedule.
Homing is open-loop: software cannot detect lost steps or a missing motor supply.
Application code lives in `main/`; hardware access is in `components/hal_drivers/`.

**Powered holding is continuous, not a timed trial.** It uses the final drive
phase without extra steps; depending on phase, one or both coils remain
energized. Motion timing and the 900-transition scale are unchanged.
Assembled-system powered holding was confirmed acceptable on 2026-12-09,
including startup/homing, pressure response, tilt and tested boat-vibration
retention, plus holding current and motor temperature observations. Detailed
numerical and environmental measurements were not recorded. Supervise
operation and disconnect motor power if behavior becomes abnormal. There is
no automatic thermal cutoff. Holding is lost when motor power is removed; do
not force the pointer or assume software can detect displacement. Reported
motion failures attempt standby; commissioning commands still release the
motor on completion.

## Printable dial

The [printable A4 PDF](./docs/dial/barometer-dial-50mm-A4.pdf) and
[editable SVG](./docs/dial/barometer-dial-50mm-A4.svg) suit a 50 mm
shaft-centre-to-tip needle. The dial covers 960-1040 hPa clockwise over
300 degrees, with 1000 hPa at the top, 1 hPa divisions, a 50 mm scale radius
and a 130 mm outer diameter. Weather labels are decorative, not a forecast.

Print at **100% / Actual size**, not Fit to page, and measure the included
50 mm check line before mounting. Align the homed, backed-off zero with
960 hPa.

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
standby after the batch. The shared bounded-move HAL ramps from
a 20-tick delay toward a four-tick cruise delay over 16 transitions and slows
over the final 64 transitions; short moves use only part of the ramp.
Both builds use a 1 kHz FreeRTOS tick from `sdkconfig.defaults`. Cruise is roughly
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
The normal environment remains the default and now enables automatic homing
and pressure-driven movement. Commissioning remains serial-command-only.

## Host tests

With Windows GCC, gcov, and PlatformIO's installed ESP-IDF Unity source:

```powershell
.\tests\host\run-tests.ps1
```

Pass `-UnityDir` to use another Unity source directory. Build and coverage
outputs are stored under `.pio\host-tests`. These tests use fakes and do not
validate physical motor movement.

## Project documentation

- [Operator and maintenance guide](./docs/operator-maintenance-guide.md)
- [Assembly and wiring guide](./docs/assembly-and-wiring-guide.md)
- [Hardware acceptance test record](./docs/hardware-acceptance-test.md)
- [Troubleshooting guide](./docs/troubleshooting-guide.md)
- [Developer architecture guide](./docs/developer-architecture.md)
- [Requirements specification](./docs/project-specification.md)
