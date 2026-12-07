# Revised Schematic Hardware Review Findings

**Project:** ESP32 analog barometer

**Review date:** 2026-12-07

**Status:** Historical review of version 2. See the
[version 3 findings](./hardware-review-findings-ver-3.md) for the latest
review. The apparent PWM/GPIO conflict was disproved by the version 2 netlist,
but its 5 V PWM inputs exceed the specified high-input range at VCC = 3.3 V.

This review covers the user-provided `Barometer Electronics ver 2.pdf`
(sheet 1/1, dated 2026-12-07) and compares it with the original findings,
project specification, component datasheets, and the user-provided
`Net-list ver. 2`. The revised PDF is included in the repository at
[Barometer Electronics ver 2.pdf](./schematics/Barometer%20Electronics%20ver%202.pdf).
Confirm these findings against the released schematic, BOM, and assembled
board. The supplied netlist is not stored in the repository.

## Findings

### HW-01 — PWM net connectivity

The supplied netlist resolves the apparent ambiguity in the schematic:
TB6612FNG `IC1` pin 23 (`PWMA`) and pin 15 (`PWMB`) are both on the `+5V` net.
`IC1` pin 17 (`BIN1`) is on `N$7` with ESP32 `U1` pin `J2-11` (`IO27`).
Therefore `PWMA` does **not** share GPIO27, and neither PWM input is shown
driven by GPIO12. `U1` pin `J2-13` is labelled `IO12`, but the netlist does not
place it on a net.

This confirms PWM inputs are tied to the 5 V net rather than GPIO-controlled.
Correction: the TB6612FNG datasheet specifies a control-input high maximum of
VCC + 0.2 V (page 5). With VCC at 3.3 V, a nominal 5 V input exceeds that
range. Version 3 connects both PWM inputs to 3.3 V instead.

No firmware GPIO mapping change for `PWMA` or `PWMB` is indicated by this
netlist. If PWM speed control is desired later, assign each input an
independent control signal and update the project pin mapping and firmware
consistently.

### HW-02 — STBY mapping is consistent

`STBY` is routed to GPIO32, consistent with the project pin mapping. Preserve
this assignment and verify the active/standby behavior on the assembled board.

### HW-05 — I2C pull-ups are shown; bus validation remains

The revised sheet shows R2 and R3 as 4.7 kΩ pull-ups to 3.3 V, with SDA/SCL
routed to GPIO21/GPIO22. Confirm whether the assembled CJMCU-680 module adds
other pull-ups, and verify bus voltage, rise time, and operation at 100 kHz.

### HW-06 — C4 value is corrected in the drawing

C4 is labelled 0.1 µF on the revised sheet, correcting the original drawing's
0.1 nF label. Verify the BOM, PCB revision, and fitted component match.

## Previous finding status

| Finding | Revised-sheet status |
|---|---|
| HW-01: PWM inputs unconnected | Both inputs are connected to `+5V`, but that exceeds the specified control-input high range at VCC = 3.3 V. Corrected in version 3. |
| HW-02: STBY mapping | Consistent: STBY is routed to GPIO32. |
| HW-05: I2C pull-ups | 4.7 kΩ pull-ups are shown; module and bus validation remain. |
| HW-06: C4 value | Corrected to 0.1 µF in the drawing; BOM and assembly confirmation remain. |

## Validation required before normal motor operation

- [ ] Do not use the version 2 PWM wiring with VCC at 3.3 V; use the corrected
  version 3 wiring and verify the assembled input voltages.
- [ ] Verify `STBY`, logic levels, motor supply, driver supply, and coil current
  on the assembled board.
- [ ] Confirm the exact X27.168 motor variant and coil wiring.
- [ ] Measure the four-state sequence's direction and degrees per transition.
- [ ] Establish a safe stop-approach procedure and verify the usable travel,
  homing count, and repeatability.
- [ ] Test pointer drift/backlash with `STBY` low against the required display
  tolerance.
- [ ] Confirm assembled I2C pull-ups, bus levels, rise time, and 100 kHz
  operation.
- [ ] Confirm C4 is 0.1 µF in the BOM and on the assembled board.
- [ ] Record board revision, motor variant, supply conditions, measurements,
  and pass/fail results in the project specification.

## Sources

- [Revised schematic](./schematics/Barometer%20Electronics%20ver%202.pdf),
  sheet 1/1, dated 2026-12-07
- User-provided `Net-list ver. 2` (not stored in this repository)
- [Original hardware review findings](./hardware-review-findings.md)
- [Project specification](./project-specification.md)
- [X27 series datasheet](./datasheets/SP_X27_e_C.pdf)
- [TB6612FNG datasheet](./datasheets/TB6612FNG_datasheet_en_20141001.pdf)
- [BME680 datasheet](./datasheets/bst-bme680-ds001.pdf)
