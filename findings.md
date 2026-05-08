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

## Markdown Claims Checked
_Pending._

## Confirmed Corrections
_Pending._

## Unresolved Questions
_Pending._
