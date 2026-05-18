# 23AB Firmware

Smart bead firmware for the 23AB_02 board on Nordic nRF54L15, built with nRF Connect SDK and Zephyr RTOS.

## Hardware

- MCU: Nordic nRF54L15
- IMU: BMI1720 on I2C_0
- Fuel gauge: LP6248 on I2C_1
- Microphone: MSM261 on PDM
- LED: single-wire digital RGB LED on P1.12
- NFC: nRF54L15 integrated NFCT on P1.02 / P1.03
- Logging: RTT only on the reviewed board definition

## Build

Use the repository build wrapper so the Zephyr environment is configured consistently:

```bash
./build.sh
```

For a clean rebuild after DTS, Kconfig, or board changes:

```bash
./build.sh --pristine
```

For verbose troubleshooting:

```bash
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware -v
```

## Flash

```bash
west flash -d build/firmware
```

## Logs

Bring-up diagnostics are routed through RTT. UART console is intentionally disabled because P1.12 is used by the LED data line.

```bash
JLinkRTTViewer
# or
JLinkRTTClient
```

## Tests

### Static checks

```bash
python3 firmware/tests/static/test_23ab_pinmap.py
python3 firmware/tests/static/test_23ab_docs_consistency.py
```

### Host unit tests

The repository contains `native_sim` suites for:

- `firmware/tests/unit/rms_service`
- `firmware/tests/unit/motion_service`
- `firmware/tests/unit/app_state_machine`

Example invocation:

```bash
west build -b native_sim firmware/tests/unit/rms_service -t run
```

Note: in the current Zephyr setup, `native_sim` relies on the POSIX architecture and does not run on this macOS environment. Use Linux, CI, or a Linux VM/container for host-test execution.

## Day 1 Board Bring-Up

For the full reviewed checklist, see `docs/hardware/23AB_02_BRINGUP_DEBUG_GUIDE.html`.

### Hardware requirements

Before running bring-up, prepare:

- 23AB_02 target board with nRF54L15
- J-Link or compatible SWD probe
- Stable board power
- RTT viewer on the development machine
- Optional phone with nRF Connect and NFC reader capability for BLE/NFC validation

### Bring-up procedure

1. Build the firmware:
   ```bash
   ./build.sh --pristine
   ```
2. Flash the image:
   ```bash
   west flash -d build/firmware
   ```
3. Open RTT and capture boot logs.
4. Check for the current self-test sequence:
   ```text
   [TEST] Starting board self-test...
   [TEST] mic pass
   [TEST] fuel gauge pass
   ```
   Or, if LP6248 does not respond yet:
   ```text
   [TEST] fuel gauge not detected (check I2C_1 P1.08/P1.07) - non-fatal
   ```
5. After self-test, confirm runtime initialization logs for BLE, NFC, IMU, and microphone.

### What the current self-test really covers

The board self-test is intentionally narrow at the moment:

- `mic_init()` must succeed
- `fuel_gauge_init()` is attempted, but failure is non-fatal

It does **not** currently prove:

- LED protocol timing
- IMU communication
- BLE connection flow
- NFC field detection
- real battery telemetry correctness

### Expected runtime signals

Useful log lines during bring-up include:

```text
[BOOT] Initializing BLE services
[BOOT] BMI1720 chip ID: 0x1B
[MAIN] Battery: ...
[MAIN] Charger: not charging, Wireless: inactive
```

### Failure behavior

If self-test fails, the firmware enters safe mode and blinks the LED red. It does not continue booting "for debug."

## Architecture

- `src/main.c` - startup, periodic loop, module initialization
- `src/board/` - board metadata and logging assumptions
- `src/drivers/` - low-level peripheral wrappers
- `src/services/` - runtime services for BLE, audio, light, motion, export, RMS
- `src/app/` - self-test and application state machine

## Current module readiness

### Solid foundations

- nRF54L15 board definition, pin mapping, and RTT logging path
- BLE sources are included in the build when `CONFIG_BLE_ENABLED=y`
- NFC Type 2 Tag path is wired into the main firmware

### Partially validated on hardware

- BMI1720 initialization path
- PDM microphone initialization path
- BLE advertising / GATT path
- NFC payload setup path

### Known gaps

- LP6248 driver register map and conversion formulas still need the official datasheet
- 4054 charger status pins are not connected to MCU on 23AB_02 V2
- NU1680 status/control I2C is disabled in the current reviewed board DTS
- `firmware/tests/hil/` is only a baseline manual process today, not automated HIL

## Known limitations

- Fuel-gauge values are not production-trustworthy until LP6248 register semantics are verified
- Wireless-charger telemetry is not available on the current board revision
- Charger state logs are fallback values when no 4054 status pins are routed
- Host unit tests need Linux-based execution for `native_sim`

## Related docs

- `docs/hardware/23AB_02_circuit_analysis.md`
- `docs/hardware/23AB_02_PIN_MAPPING_GUIDE.md`
- `docs/hardware/23AB_02_BRINGUP_DEBUG_GUIDE.html`
- `firmware/tests/hil/README.md`
