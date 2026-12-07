# TechCircle Copilot ESP32 Demo

A small ESP32 firmware project to use as a starting point for demonstrating
GitHub Copilot in embedded development.

The starter firmware writes a periodic heartbeat to the serial monitor. It
doesn't depend on a particular GPIO or onboard LED.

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

The monitor should show a startup message followed by a heartbeat every second.
The firmware is currently a starter only; the sensor and motor control are not
implemented yet. Application code lives in `main/`; the planned hardware
abstraction layer lives in `components/hal_drivers/` (the name `hal` is
reserved by an internal ESP-IDF component).

## Host tests

With Windows GCC, gcov, and PlatformIO's installed ESP-IDF Unity source:

```powershell
.\tests\host\run-tests.ps1
```

Pass `-UnityDir` to use another Unity source directory. Build and coverage
outputs are stored under `.pio\host-tests`. These tests exercise the proposed
pressure scale only; they do not enable or validate motor movement.
