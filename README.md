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
single phase and return to standby after a nominal 100 ms.
Commands `step+10` and `step-10` perform ten transitions in the selected
direction, returning to standby between transitions and after the batch. Send
one command at a time and wait for `Command completed` before sending another.
There is no stop detection or serial stop during a batch: observe the pointer
and disconnect motor power if movement or noise becomes abnormal. The former
`home-` sweep is not supported. These commands do not establish home or enable
normal pressure-based movement.
`home-test` is a supervised trial: it requests 1,050 counterclockwise
transitions followed by 15 clockwise transitions. It does not detect the stop
or verify zero. Serial input aborts between transitions and leaves the command
processor stopped until reset; disconnect motor power for an immediate stop.
Isolate the motor during any reset or upload, as described above. These counts
and the 5-degree back-off are not yet validated on the hardware.
Initial alignment can move the pointer by more than one transition; monitor
it and stop if behavior is unexpected. Neither motor travel nor homing is
validated. The normal environment remains the default.

## Host tests

With Windows GCC, gcov, and PlatformIO's installed ESP-IDF Unity source:

```powershell
.\tests\host\run-tests.ps1
```

Pass `-UnityDir` to use another Unity source directory. Build and coverage
outputs are stored under `.pio\host-tests`. These tests use fakes and do not
validate physical motor movement.
