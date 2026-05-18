# 23AB_02 Non-LP6248 Bring-Up Readiness Findings

Working notes for the 2026-05-18 review and remediation pass.

## Hardware Baseline

- MCU: nRF54L15 / 54L15.
- NFC: `NFC1=P1.02`, `NFC2=P1.03`; no external NFC controller.
- LED: single-wire digital LED DIN on `P1.12`.
- PDM: `MP_CLOCK=P1.06`, `MP_DATA=P2.10`; `P1.06` consumes AIN2.
- IMU: BMI1720 on I2C_0, `SCL=P2.01`, `SDA=P2.05`; no INT1/INT2.
- Fuel gauge: LP6248 on I2C_1, `MAX_SCL=P1.08`, `MAX_SDA=P1.07`; register map still excluded from this pass.
- Wireless charger: NU1680 exists, but current V2 firmware must treat MCU control/status as optional because the reviewed board does not assign NU1680 SCL/SDA to MCU.
- Charger: 4054 exists; current firmware cannot rely on a readable MCU status pin.

## Findings Closed By This Pass

- Boot strictness: self-test or app init failures previously risked blocking broad bring-up. Added `CONFIG_BRINGUP_STRICT_BOOT`; default bring-up mode logs and continues, strict mode preserves safe-mode/reboot behavior.
- Board self-test coverage: self-test now probes non-LP6248 modules via LED init/off, BMI1720 init/chip-id read, PDM init, NFC init, charger init, and wireless charger init. LP6248 remains documented as non-fatal.
- Light service startup: `main.c` now calls `light_service_init()` after LED driver initialization so the LED service enters the main loop from a known state.
- Stale test dependencies: motion tests no longer reference BMI270; app-state tests no longer compile the old PWM LED driver.
- Motion test setup: motion unit setup now completes the 100-sample gyro calibration phase before assertions.
- Static readiness gate: added `firmware/tests/static/test_non_lp6248_bringup_readiness.py` to guard strict boot config, non-blocking bring-up logs, self-test probes, and stale hardware names.

## Remaining Hardware Risks

- LP6248: still requires official datasheet/register confirmation and is intentionally out of scope for this pass.
- BMI1720 double-tap: driver and motion path can be compiled and brought up, but double-tap behavior still needs real-device validation because the current board baseline has no IMU interrupt line and the feature depends on polled status behavior.
- PDM quality: static/build checks only prove initialization paths, not actual audio quality or microphone acoustic performance.
- 4054/NU1680 observability: current firmware can avoid blocking bring-up, but cannot claim reliable charger/wireless telemetry without board-level readable status/control lines.

## Verification

- `python3 firmware/tests/static/test_non_lp6248_bringup_readiness.py`: PASS
- `python3 firmware/tests/static/test_23ab_pinmap.py`: PASS
- `python3 firmware/tests/static/test_23ab_docs_consistency.py`: PASS
- `./build.sh --pristine`: PASS, Flash `166552 B / 1428 KB (11.39%)`, RAM `37432 B / 188 KB (19.44%)`
- `west build -b native_sim -d build/test_app_state_machine firmware/tests/unit/app_state_machine -t run`: blocked by macOS platform limitation, `The POSIX architecture only works on Linux`
