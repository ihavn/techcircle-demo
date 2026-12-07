# Version 3 Schematic Hardware Review

**Project:** ESP32 analog barometer

**Review date:** 2026-12-07

**Status:** Desk review complete. No PWM/GPIO wiring conflict was found in the
supplied version 3 netlist. Bench validation remains necessary before normal
motor operation; the proposed motion counts and direction are not approved.

Subsequent user-reported bench observations are recorded in the
[project specification](./project-specification.md#53-still-requires-bench-validation).
This review's findings and checklist describe the original desk review, not
proof that the assembled board meets all requirements.

The review used [Barometer Electronics ver 3.pdf](./schematics/Barometer%20Electronics%20ver%203.pdf),
sheet 1/1 dated 2026-12-07 12:10, and
[Net-list ver. 3](./schematics/Net-list%20ver.%203), exported at 12:11.
A netlist describes intended connections, not the voltages or behavior of the
assembled board.

## Findings

### PWM inputs and GPIO mapping

The version 3 netlist connects TB6612FNG `IC1` pin 23 (`PWMA`), pin 15
(`PWMB`), and pin 20 (`VCC`) to `+3.3V`. GPIO27 connects to `BIN1`, not to
either PWM input. The TB6612FNG datasheet specifies a control-input high range
of 0.7 × VCC to VCC + 0.2 V (page 5), so a PWM input tied to the same 3.3 V
rail as VCC is within that specified range during normal powered operation.

This corrects version 2: its netlist connected the PWM inputs to `+5V` with VCC
at 3.3 V, exceeding the specified high-input maximum. Verify the actual rail
and input voltages on the assembled version 3 board.

The netlist also matches the documented pin plan:

| Signal | Netlist connection |
|---|---|
| AIN1 / AIN2 | GPIO25 / GPIO26 |
| BIN1 / BIN2 | GPIO27 / GPIO14 |
| STBY | GPIO32 |
| SDA / SCL | GPIO21 / GPIO22 |
| Reserved header signal | GPIO33, with 4.7 kΩ pull-up to 3.3 V |

### Motor identification and movement

The motor is marked `X27 168` and `105>20*5`, as reported by the user. The
exact manufacturer's datasheet for this particular motor is unavailable; the
meaning of the second marking is unverified. The user wishes to try the motor,
but the marking alone does not establish its electrical or mechanical limits.

The supplied netlist connects motor pins 1/2 to AO1/AO2 and pins 4/3 to
BO1/BO2. This agrees with the coil pairs in the X27 series datasheet, page 6,
but actual coil wiring and resistance must be checked on the motor. The
datasheet's 1/3-degree partial-step resolution does not by itself validate the
project's four-state sequence. Direction, degrees per transition, safe
homing, usable travel, and unpowered pointer retention require measurement.
The proposed 600-step scale and 650-step homing sweep remain unapproved.

### Power and decoupling

The user reports that the 5 V supply comes from a buck converter. The netlist
connects `+5V` to the ESP32 `EXT_5V` and TB6612FNG VM pins, and `+3.3V` to
the driver's VCC. Confirm the assembled supply voltages and grounding, and
check the exact ESP32 board's USB/external-power behavior before connecting
both supplies. The TB6612FNG datasheet application diagram (page 7) calls for
the decoupling capacitors to be placed close to the IC.

### I2C and C4

The version 3 schematic shows R2 and R3 as 4.7 kΩ pull-ups to 3.3 V. The user
confirms the pull-ups are correct. Verify the assembled bus voltage and 100 kHz
operation; the confirmation does not by itself establish measured bus timing.
C4 is labelled 0.1 µF in the schematic; confirm the BOM and fitted component.

## Bench-validation checklist

- [ ] Verify the version 3 netlist against the assembled board; measure driver
  VCC, VM, PWM-input voltages, STBY behavior, and coil current.
- [ ] Verify the motor's coil pairs and resistance; record the measurement and
  markings without assuming the unidentified marking's meaning.
- [ ] Determine the actual sequence direction and degrees per transition using
  a controlled bench setup; establish a safe stop-approach procedure.
- [ ] Validate usable travel, homing direction and count, and zero repeatability
  before using the proposed pressure scale or normal motion.
- [ ] Measure pointer retention with STBY low against the required display
  tolerance.
- [ ] Verify I2C bus voltage and operation at 100 kHz.
- [ ] Confirm C4 value, decoupling placement, supply arrangement, and behavior
  when USB and the buck converter are connected.
- [ ] Record board revision, motor markings, supply conditions, measurements,
  and pass/fail results in the project specification.

## Sources

- [Version 3 schematic](./schematics/Barometer%20Electronics%20ver%203.pdf)
- [Version 3 netlist](./schematics/Net-list%20ver.%203)
- [Version 2 review](./hardware-review-findings-2026-12-07.md)
- [Project specification](./project-specification.md)
- [X27 series datasheet](./datasheets/SP_X27_e_C.pdf)
- [TB6612FNG datasheet](./datasheets/TB6612FNG_datasheet_en_20141001.pdf)
- [BME680 datasheet](./datasheets/bst-bme680-ds001.pdf)
