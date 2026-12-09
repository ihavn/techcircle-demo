# Troubleshooting Guide

Check the [operator guide](./operator-maintenance-guide.md) before recovery and
disconnect motor power for immediate shutdown.

## Sensor initialization fails

Symptoms:

- `Sensor initialization failed`
- No normal sampling task starts
- No pressure readings appear

Checks:

- Measure SDA/SCL voltages and continuity.
- Confirm 4.7 kOhm pull-ups and 100 kHz operation.
- Confirm the module reports address `0x76`.
- Verify C4 and sensor decoupling.
- Check 3.3 V power.

Recovery:

- Restore power and reset after wiring is corrected.
- The firmware does not start pressure sampling after sensor initialization
  failure.

## Stepper initialization fails

Symptoms:

- `Stepper init failed`
- `needle movement inhibited`

Checks:

- Verify STBY, AIN1, AIN2, BIN1, BIN2 and VM wiring.
- Verify 3.3 V driver VCC and 5 V motor VM.
- Confirm the pointer and shaft are not mechanically obstructed.

The sampling task can continue while position-based movement remains inhibited.

## Homing fails or position becomes unknown

Symptoms:

- `Homing failed`
- `Motion failure`
- No further pressure-driven movement

Recovery:

- Remove motor power.
- Confirm free pointer travel and motor supply.
- Restore both supplies together.
- Restart the firmware and supervise homing.

Do not attempt to infer that the current pointer angle matches tracked software
position. The firmware has no position feedback.

## Needle moves the wrong direction

Stop the motor. Confirm motor coil-pair wiring and the accepted bench convention:

- `step+` is clockwise.
- `step-` is counterclockwise.

Do not change the application scale or direction silently. Update the hardware
review and project specification if the motor or wiring convention differs.

## Pointer stalls, hums or moves abnormally

- Disconnect motor power immediately.
- Check for dial or enclosure contact.
- Verify motor supply and coil pairing.
- Check supply voltage and wiring under load.
- Verify the pointer is not too tight on the shaft.
- Verify there is no mechanical obstruction at either stop.

There is no automatic thermal cutoff. Stop operation if temperature or noise
becomes abnormal.

## STBY remains high or the motor stays energized

An energized motor can produce holding torque and heat. STBY high is active
driver operation; STBY low is standby.

Checks:

- Measure GPIO32 and STBY independently.
- Verify the STBY trace reaches the TB6612FNG.
- Verify reset and power-up behavior with an external interlock.
- Check whether the log reports a standby failure.

A standby failure means the software must not claim that the motor is safely
de-energized.

## Pointer moved while motor power was removed or the instrument was disturbed

Remove all power, restore both supplies, and restart for a fresh homing run.
Do not rely on the previous tracked position or pressure value.

## BME680 read fails after initialization

The firmware logs the sensor error, skips that reading and preserves the known
position. It does not move the needle and does not change the fixed two-second
scheduled interval.

If pressure continues to fail:

- Check sensor power and I2C wiring.
- Check for bus contention.
- Inspect the ESP32 serial logs.

## Commissioning command does not complete

- Wait for `Command completed` before another command.
- Check that the line is terminated with Enter.
- For `home-test` or `home-300`, send `x` to abort.
- Reset after an abort or motion error.
- Keep motor power isolated during reset or upload.
