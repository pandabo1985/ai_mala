# 23AB HIL Bring-Up Baseline

This directory stores hardware-in-the-loop bring-up assets for the 23AB_02 nRF54L15 board.

## Current status

There are no automated HIL scripts yet. The purpose of this file is to make the real-device validation path explicit so the directory is not left empty.

## Minimum manual checklist

1. Build with:
   ```bash
   ./build.sh --pristine
   ```
2. Flash with:
   ```bash
   west flash -d build/firmware
   ```
3. Open RTT and save the boot log.
4. Record whether the following signals were observed:
   - self-test start
   - `mic pass`
   - `fuel gauge pass` or non-fatal warning
   - BLE services initialized
   - BMI1720 chip ID reported as `0x1B`
   - NFC payload readable from a phone
   - BLE advertising visible as `ARCH_BEAD`
5. Record any safe-mode LED blink event and the preceding RTT lines.

## Evidence template

Use a simple per-run note with:

- board serial / board label
- firmware build timestamp
- flash command used
- RTT excerpt
- BLE result
- NFC result
- IMU result
- microphone init result
- fuel gauge result
- open issues

## Related docs

- `docs/hardware/23AB_02_BRINGUP_DEBUG_GUIDE.html`
- `firmware/README.md`
