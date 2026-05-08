# 23AB_02 Hardware Analysis Review Findings

Working notes for source-backed review. Keep PDF facts, Markdown claims, confirmed corrections, and unresolved questions here.

## Sources
- `docs/reference/23AB_02.pdf`
- `docs/reference/51 - 设计 - 核心IC清单与引脚匹配V2.pdf`
- `docs/hardware/23AB_02_circuit_analysis.md`

## Extracted PDF Facts
- `23AB_02.pdf`: `pdfinfo` reports 1 page, KiCad/Eeschema PDF, created `2026-04-14 00:31:35 CST`.
- `51 - 设计 - 核心IC清单与引脚匹配V2.pdf`: `pdfinfo` reports 5 pages, Chromium/pdfcpu PDF, created `2026-04-18 12:09:47 CST`.
- `23AB_02.pdf` text extraction directly shows U2 `NU1680`, U5 `4054`, U1 `7133`, U3 `54L15`, U4 `BMI1720`, U6 `LP6248`, U7 `MSM261`, and U8 LED-related labels.
- `23AB_02.pdf` text extraction directly shows MCU/net pairings including `P1.08/CLK16M/EXTREF` with `MAX_SCL`, `P1.07/ASI[1]/AIN3` with `MAX_SDA`, `P2.10/TRACEDATA[3]` with `MP_DATA`, `P1.06/ASO[1]/AIN2` with `MP_CLOCK`, `P1.02/NFC1`, `P1.03/NFC2`, and `P2.01`/`P2.05` near IMU `SCL`/`SDA`.
- V2 PDF prose extraction confirms: PDM uses MCU-provided clock; `P1.06 -> AIN2`; IMU does not use `INT1/INT2`; LP6248 does not use `ALRT`; `P1.08 -> EXTREF / CLK16M / CK`; `P1.07 -> AIN3`; V2 changes to independent `I2C_0` for IMU and `I2C_1` for LP6248; firmware migration `nRF52840 -> nRF54L15`; LED changes from 3 GPIO/RGB transistor drive to single-bus digital LED with `P0.xx` not final; `AD_Vbat` is canceled; NU1680 has SCL/SDA pins but V2 does not assign them to MCU.
- V2 PDF table text is incomplete in `pdftotext -layout`; use rendered pages and any repo sidecar extraction to verify exact table cells.
- Rendered/inspected schematic PNG regions:
  - U3 left side: net label `LED` is attached to package pin `A3`; the adjacent pin function row is `P1.12/ASI[3]/AIN5`. This conflicts with V2's `LED = P0.xx` pending assignment, and the user confirmed `23AB_02.pdf` schematic is the source of truth.
  - U8: pin `DIN` goes through `R8 100R` to net label `LED`; U8 `VDD` is `+BAT`, `GND` is grounded, `DOUT` appears unconnected.
  - U6 LP6248: `CELL` connects to `+BAT`; `VDD` connects to `+3V0`; `SDA/MAX_SDA` and `SCL/MAX_SCL` have 4.7k pullups to `+3V0`; `QSTRT` is tied to GND; `ALRT` is unconnected.
  - U4 BMI1720: `SDA`/`SCL` have 4.7k pullups to `+3V0`; `INT1` and `INT2` are unconnected; `VDDIO` and `VDD` connect to `+3V0`.

## Markdown Claims Checked
- Core IC list checked against V2 PDF and schematic: U3 nRF54L15, U4 BMI1720, U7 MSM261, U6 LP6248, U2 NU1680, U5 4054 match; U8 digital LED and U1 7133 are schematic-only supplemental devices.
- PDM claims checked: V2 and schematic agree on `MP_CLOCK=P1.06` and `MP_DATA=P2.10`; `P1.06` consumes AIN2.
- IMU claims checked: V2 and schematic agree on `SCL=P2.01`, `SDA=P2.05`, no INT1/INT2 use, and polling.
- LP6248 claims checked: V2 and schematic agree on `MAX_SCL=P1.08`, `MAX_SDA=P1.07`, no ALRT interrupt, `CELL=Battery+`; schematic additionally shows `VDD`/I2C pullups on `+3V0` and `QSTRT` tied to GND.
- NFC claims checked: V2 and schematic agree on `NFC1=P1.02`, `NFC2=P1.03`; no external NFC controller is present in the current source set.
- NU1680 claims checked: schematic has NU1680 SCL/SDA/status/control pins, but V2 does not assign them to MCU; firmware should not assume NU1680 I2C control.
- 4054 claims checked: schematic shows one status-related net, `BAT_Full`, connected to U5 `CHRG`; it is not a second independent `BAT_Full` pin.
- LED claims checked: protocol/module change to single-bus digital LED is supported by V2 and schematic; MCU GPIO is resolved to schematic `P1.12` per user confirmation.

## Confirmed Corrections
- Applied to `docs/hardware/23AB_02_circuit_analysis.md`: the analysis now explicitly records that LED source conflict is resolved in favor of `23AB_02.pdf`.
- Applied to `docs/hardware/23AB_02_circuit_analysis.md`: the LED rows in system architecture, MCU summary, LED module analysis, and firmware adaptation table now use `P1.12`.
- Applied to `docs/hardware/23AB_02_circuit_analysis.md`: LP6248 section now distinguishes `CELL = Battery+` from `VDD`/SDA/SCL pullups on `+3V0`.
- Applied to `docs/hardware/23AB_02_circuit_analysis.md`: U5 4054 section now treats `BAT_Full / ~CHRG` as one net on the 4054 `CHRG` pin, not two independent status outputs.

## Resolved Questions
- LED MCU pin source of truth: user confirmed `23AB_02.pdf` schematic is authoritative, so LED DIN is documented as U3 A3 / `P1.12/ASI[3]/AIN5`.
