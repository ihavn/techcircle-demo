# Hardware Acceptance Test Record

Use this page for each materially different board, motor, supply, dial or
installation. Results reported here supplement the
[project specification](./project-specification.md); they do not replace it.

**Test assembly:**

| Field | Value |
|---|---|
| Board/microcontroller | |
| ESP32 board revision | |
| BME680 module or address | |
| TB6612FNG board revision | |
| Motor marking | |
| Motor coil resistance | |
| Controller supply | |
| Motor supply | |
| Firmware environment/build | |
| Firmware date/hash | |
| Dial/needle configuration | |
| Test date and operator | |

## Safety preconditions

- [ ] Motor and pointer are isolated during upload/reset.
- [ ] STBY can be held low with a hardware interlock.
- [ ] Coil pairs and direction are checked.
- [ ] Immediate motor-power isolation is available.
- [ ] USB and buck-converter supply interaction is understood.
- [ ] Pointer can move freely within the accepted travel.

## Assembly observations

Record measurements rather than assumptions:

| Check | Result | Pass/fail |
|---|---|---|
| 3.3 V driver VCC | | |
| 5 V motor VM | | |
| STBY low during reset | | |
| PWMA/PWMB voltage | | |
| I2C bus voltage | | |
| I2C operation at 100 kHz | | |
| C4 value and placement | | |
| A coil resistance | | |
| B coil resistance | | |

## Motor acceptance

| Check | Acceptance condition | Observed result | Pass/fail |
|---|---|---|---|
| `step+` direction | Clockwise | | |
| `step-` direction | Counterclockwise | | |
| Homing repeatability | Several starting positions return to accepted zero | | |
| 300-degree range | 900 clockwise transitions reach accepted end | | |
| Opposite-stop clearance | No forced contact at either accepted limit | | |
| Motion profile | No abnormal stall, noise or skipped motion | | |
| Mechanical display tolerance | +/-0.5 hPa (+/-1.875 degrees) | | |

## Integrated acceptance

| Check | Acceptance condition | Observed result | Pass/fail |
|---|---|---|---|
| Startup homing | Completed with both supplies present | | |
| Pressure response | Movement follows accepted pressure scale | | |
| Gentle tilt retention | Pointer remains accepted to tolerance | | |
| Powered holding current | Measured and user-acceptable for this assembly | | |
| Motor equilibrium temperature | Measured and user-acceptable for this assembly | | |
| Tested vibration/heel retention | Pointer remains accepted under test conditions | | |
| Power restoration | Fresh startup is stable and repeatable | | |
| Pressure scale | 960-1040 hPa maps to 0-900 steps | | |

## Known limitations

- Acceptance of the user's existing assembly is reported in the specification,
  but detailed numeric current, temperature, pointer-angle and environmental
  measurements were not supplied.
- Absolute pressure accuracy is uncalibrated.
- These checks are not a marine certification.
- Operating limits beyond the tested assembly and conditions remain TBD.
- No numeric thermal cutoff or automatic thermal protection is implemented.
- Holding torque is not position feedback.

Sign-off:

| Role | Name | Date | Result |
|---|---|---|---|
| Operator | | | |
| Reviewer | | | |
