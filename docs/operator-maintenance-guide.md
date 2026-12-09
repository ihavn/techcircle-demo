# Operator and Maintenance Guide

This guide describes normal operation and supervised maintenance for the
assembled ESP32 analog barometer. The
[project specification](./project-specification.md) is the requirements source
of truth.

## Before first startup

1. Complete the assembly checklist in
   [assembly-and-wiring-guide.md](./assembly-and-wiring-guide.md).
2. Verify the TB6612FNG STBY control is low during reset or power-up.
   Do not rely on firmware to guarantee a safe reset state.
3. Turn off both controller and motor supplies.
4. Upload or restart only with the motor or motor supply isolated.
5. After upload or reset, turn off both supplies before reconnecting the motor.
   Restore controller and motor supplies together for a fresh startup.
6. Supervise automatic homing and the first pressure response.

Disconnect motor power immediately if the pointer moves unexpectedly, the
motor stalls or vibrates abnormally, or the pointer approaches a stop with
uncontrolled force.

## Normal operation

The normal `esp32dev` firmware:

- Initializes the BME680.
- Marks the needle position as unknown until homing succeeds.
- Performs 1,050 counterclockwise transitions, followed by 15 clockwise
  transitions, to establish the 960 hPa candidate zero.
- Samples pressure every two seconds.
- Maps 960 hPa to step 0 and 1040 hPa to step 900.
- Moves only when the target differs from the tracked position by at least
  two steps.
- Keeps the final coil phase energized between readings. This provides holding
  torque but is not position feedback.

The firmware cannot detect a displaced pointer, loss of motor power, or a
mechanical stop. A fresh homing run is required after a position is no longer
trusted.

## Sensor or motor errors

Sensor read failures leave the current position unchanged. The next scheduled
reading is still attempted.

If homing or a normal move fails, the firmware marks the position unknown and
inhibits further position-based movement. It attempts to put the motor in
standby, but a standby failure means safe de-energization must not be assumed.

The serial monitor is at 115200 baud:

```powershell
pio device monitor
```

Relevant log tags include `techcircle_demo`, `barometer_app`, `hal_bme680`,
`hal_stepper`, and `commissioning`. Do not treat a successful upload or a
healthy build as hardware acceptance.

## Commissioning mode

Use the separate commissioning environment only for supervised bench testing:

```powershell
pio run -e commissioning -t upload
pio device monitor -p COM8 -b 115200
```

Commissioning does not run normal startup homing or pressure sampling. It
supports `step+`, `step-`, `step+10`, `step-10`, `home-test`, and `home-300`.
The commands can move the pointer substantially from its start position.

Safety rules:

- Isolate motor power during upload and reset.
- Observe the pointer continuously.
- Send one command and wait for `Command completed`.
- For a home trial, send `x` to abort. Any character other than CR or LF aborts
  while the trial is in progress; an abort stops the command processor until
  reset.
- Do not use commissioning as a stop-detection or unattended operation mode.

## Maintenance and recovery

- Remove motor power before reconnecting or changing wiring.
- After a power outage, inspect alignment and run a fresh startup homing cycle
  with both supplies restored.
- If the pointer is forced or displaced while holding is energized, do not
  assume tracked position is accurate.
- Remove all motor power before service.
- Remove pointer or dial pressure without forcing the shaft.
- There is no automatic thermal cutoff. Observe motor temperature and current
  during future changes to the firmware, supply, duty cycle, or mechanical load.
- Do not infer numeric absolute pressure accuracy: reference calibration was
  not performed.
