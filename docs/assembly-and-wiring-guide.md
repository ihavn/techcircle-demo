# Assembly and Wiring Guide

This guide is a practical assembly checklist for the version 3 netlist.
It supplements, and does not replace, the source schematic and
[project specification](./project-specification.md).

## Supply arrangement

- Use a 3.3 V controller and driver VCC rail.
- Use 5 V for TB6612FNG VM and the ESP32 external supply input as shown by the
  board arrangement.
- Keep controller ground and motor-driver ground common.
- Check USB and buck-converter interaction before both supplies are connected.
- Place decoupling capacitors close to the TB6612FNG.
- Verify fitted component values and rail voltages on the assembled board
  before connecting the motor.

Do not rely on firmware startup to hold STBY low during reset or power-up.
Use a verified hardware interlock or isolation while programming or resetting.

## ESP32 connections

| Function | GPIO |
|---|---:|
| I2C SDA | 21 |
| I2C SCL | 22 |
| TB6612FNG AIN1 | 25 |
| TB6612FNG AIN2 | 26 |
| TB6612FNG BIN1 | 27 |
| TB6612FNG BIN2 | 14 |
| TB6612FNG STBY | 32 |

GPIO33 is reserved for a future 4.7 kOhm pull-up 1-Wire header. Do not use it
for TB6612FNG or BME680 signals.

## I2C sensor

- The BME680 module should use SDA 21 and SCL 22 at 100 kHz.
- R2 and R3 are 4.7 kOhm pull-ups to 3.3 V in the version 3 schematic.
- Verify fitted pull-ups and bus voltages.
- The firmware probes address 0x76.
- C4 should be fitted at 0.1 uF; confirm the assembled value and placement.

## Motor wiring

- Motor pins 1/2 connect to TB6612FNG outputs AO1/AO2.
- Motor pins 4/3 connect to TB6612FNG outputs BO1/BO2.
- Check each coil pair and its resistance before motion.
- The bench-accepted model used 266 Ohms for each reported coil.
- The exact motor marking and datasheet remain limited evidence; do not infer
  torque or thermal limits that were not independently qualified.

On the bench-accepted wiring, `step+` is clockwise and `step-` is
counterclockwise. If direction differs, stop and correct wiring or report the
assembly discrepancy; do not change the direction convention without updating
the specification and tests.

## Before energizing the motor

- [ ] Verify the version 3 schematic against the assembled board.
- [ ] Measure 3.3 V driver VCC and 5 V motor VM.
- [ ] Verify PWMA/PWMB are tied to the 3.3 V rail as shown in version 3.
- [ ] Verify STBY is low before reset or power restoration.
- [ ] Confirm the motor coil pairs and resistance.
- [ ] Confirm the needle can move freely without touching the dial or enclosure.
- [ ] Isolate the motor or motor supply during firmware upload.
- [ ] Restore motor and controller supplies together for supervised startup.
- [ ] Have a method to remove motor power immediately.

## Dial alignment

- Print the dial at 100% or Actual size.
- Measure the included 50 mm check line.
- The dial covers 960-1040 hPa clockwise through 300 degrees.
- 1000 hPa is at the top.
- Homing establishes a candidate zero at 960 hPa after a 1,050-transition
  counterclockwise sweep and 15-transition clockwise back-off.
- Perform no more than the measured and accepted alignment adjustment; stop if
  pointer movement or noise is unexpected.

The weather labels are decorative. The instrument is not calibrated as an
absolute pressure reference.
