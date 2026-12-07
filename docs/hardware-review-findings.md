# Hardware Review Findings and Action List

**Project:** ESP32 analog barometer  
**Review date:** 2026-12-02  
**Status:** Historical review of the original schematic. For the latest
review, see [version 3 findings](./hardware-review-findings-ver-3.md).
Bench validation remains necessary.

This handoff records findings from comparing the project schematic with the
X27 series, TB6612FNG, and BME680 datasheets. It is not a substitute for
checking the assembled board and exact component variants.

## Immediate schematic actions

| ID | Priority | Finding | Required action |
|---|---|---|---|
| HW-01 | **Blocking** | TB6612FNG `PWMA` and `PWMB` are unconnected. The driver's internal pull-downs hold them low; with PWM low, the documented drive states become short-brake rather than motor drive. | Connect both PWM inputs to a valid high level (VCC is appropriate if PWM speed control is not used), or assign and document GPIO control. Verify the resulting netlist before motor tests. |
| HW-02 | Resolved in project docs | Schematic connects `STBY` to ESP32 GPIO32. GPIO33 goes to a 3-pin header with GND, signal, +3.3 V and a 4.7 kΩ pull-up. | Keep `STBY` on GPIO32. GPIO33/header is reserved for a possible future DS18B20 1-Wire sensor; do not use it for `STBY`. |
| HW-05 | Review | No SDA/SCL pull-up resistors are shown. Bus operation depends on undocumented pull-ups on the CJMCU-680 module. | Confirm and record the module pull-up values, or add appropriate external pull-ups. Verify rise time and bus levels on the assembled board. |
| HW-06 | Review | C4 on the TB6612FNG VM rail is labelled `0.1nF`; the driver application circuit shows 0.1 µF decoupling. | Check the intended capacitor value against the PCB/BOM and correct the schematic/BOM if the label is a typo. |

## Wiring and electrical review

The following schematic connections match the documented project pin plan:

| Signal | Schematic connection |
|---|---|
| BME680 SDA / SCL | ESP32 GPIO21 / GPIO22 |
| TB6612FNG AIN1 / AIN2 | ESP32 GPIO25 / GPIO26 |
| TB6612FNG BIN1 / BIN2 | ESP32 GPIO27 / GPIO14 |
| TB6612FNG STBY | ESP32 GPIO32 |
| X27 coil 1 | AO1 / AO2 to motor pins 1 / 2 |
| X27 coil 2 | BO1 / BO2 to motor pins 4 / 3 |

Document-based compatibility checks:

- TB6612FNG VCC at 3.3 V is compatible with ESP32 logic; its specified input
  high threshold is met by 3.3 V logic.
- The schematic's 5 V motor rail is within the TB6612FNG operating range and
  at the low end of the X27 series' stated 5–9 V operating range.
- The X27 series datasheet gives 230–290 Ω coil resistance. At 5 V this
  corresponds to approximately 17–22 mA per coil (derived); this is well below
  the TB6612FNG channel-current rating.
- BME680 SDO tied low selects I2C address `0x76`; CSB tied high selects I2C.
  The planned 100 kHz bus rate is supported.
- TB6612FNG `STBY` low makes its outputs high-impedance and places the driver
  in standby. This does **not** establish that the unpowered motor will retain
  the pointer position.

## Stepper sequence and travel: bench checks required

The TB6612FNG truth table supports the proposed both-coils-energized pattern
when both PWM inputs and `STBY` are high:

| State | AIN1 AIN2 BIN1 BIN2 |
|---|---|
| 0 | 1 0 1 0 |
| 1 | 0 1 1 0 |
| 2 | 0 1 0 1 |
| 3 | 1 0 0 1 |

The X27 datasheet documents a six-state partial-step pattern, not this
four-state sequence. It documents 1/3° partial steps and 315° mechanical
travel. A 0.5° transition for the proposed four-state sequence is a derivation,
not a confirmed motor specification. Consequently:

- The proposed 600-step dial sweep would be 300° **if** the transition is
  confirmed as 0.5°.
- The proposed 650-step homing sweep would be 325° under that same assumption,
  exceeding the stated 315° travel and intentionally reaching the stop. This
  must not be used until the actual sequence, stop behavior, rate, and
  mechanics are verified.
- If the 1/3° partial-step value is mistakenly applied to the four-state
  sequence, the counts produce different travel. Do not mix the two modes'
  step-angle assumptions.
- The proposed direction `-1` toward the stop cannot be inferred from the
  documents.
- Product decision: establish zero **at the stop**. The X27 datasheet describes
  a different procedure that backs off 5° after stop contact; the project
  intentionally does not adopt that procedure.
- The X27 datasheet's start-stop speed is approximately 250°/s at the stated
  pointer load. A proposed interval of at least 5 ms per transition is
  conservatively below that rate, but actual motion still requires controlled
  bench verification.
- Unpowered pointer retention is unquantified in the datasheet. The specified
  0.5–1° gear play and absent detent-torque value mean retention must be
  measured against the project's display tolerance.

### Bench-validation checklist

Before normal motor operation:

- [ ] Confirm the exact X27.168 variant and the assembled coil-to-driver
  wiring.
- [ ] Correct HW-01; verify both PWM inputs are high during intended drive and
  that `STBY` is low for standby.
- [ ] Verify motor supply, driver VCC, logic levels, and coil current on the
  assembled board.
- [ ] At a safe, current-limited setup, determine actual direction and degrees
  per transition for the four-state sequence; record the measurement method
  and result.
- [ ] Establish a safe step interval and verify the stop direction and
  approach procedure. Use a conservative rate and avoid prolonged forcing
  against the stop.
- [ ] Confirm whether the planned 600-step scale fits the actual dial travel
  and leaves safe margin from both stops.
- [ ] Validate homing count and direction from the full plausible starting
  range; confirm repeatability of zeroing at the stop.
- [ ] Test pointer drift/backlash with `STBY` low over the intended sampling
  interval and operating conditions; compare with the required display
  tolerance.
- [ ] Confirm BME680 module SDA/SCL pull-ups and their voltage rail; verify the
  bus on hardware.
- [ ] Check and correct the C4 value in schematic and BOM if needed.

Record measured values, board revision, motor variant, supply conditions, and
pass/fail results in the project specification before approving the proposed
step counts or enabling normal firmware motion.

## Sensor configuration note

The project has selected BME680 forced mode with temperature oversampling x1,
pressure oversampling x1, humidity skipped, IIR filter off, and gas disabled.
This is a project configuration decision; the BME680 datasheet does not define
a weather-monitoring preset. Confirm the module wiring and I2C pull-ups as
part of board validation.

## Source documents

- [Project schematic](./schematics/Barometer%20Electronics.pdf)
- [X27 series datasheet](./datasheets/SP_X27_e_C.pdf)
- [TB6612FNG datasheet](./datasheets/TB6612FNG_datasheet_en_20141001.pdf)
- [BME680 datasheet](./datasheets/bst-bme680-ds001.pdf)
- [Project specification](./project-specification.md)
