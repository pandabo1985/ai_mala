# 23AB_02 Module Implementation Review Plan

Goal: Use `docs/hardware/23AB_02_circuit_analysis.md` as the hardware baseline and review the current firmware/module implementation status feature by feature.

## Review Scope
- MCU / nRF54L15 board configuration
- Power path and +3V0 assumptions
- U2 NU1680 wireless charging
- U5 4054 charger
- U8 single-wire LED
- U4 BMI1720 IMU
- U7 MSM261 PDM microphone
- U6 LP6248 fuel gauge
- NFC
- BLE / RF-related software
- Board self-test and app/service integration

## Phases
- [complete] Establish hardware baseline and implementation inventory
- [complete] Inspect board configuration and DeviceTree mappings
- [complete] Inspect each driver/service implementation against the baseline
- [complete] Run available build/config verification
- [complete] Produce per-function review report with severity, evidence, and status
- [complete] Remediate non-LP6248 bring-up blockers approved after review
- [complete] Add non-LP6248 static readiness gate
- [complete] Re-run static checks and target pristine build
- [complete] Completion audit against the requested deliverable

## Errors Encountered
| Error | Attempt | Resolution |
|-------|---------|------------|
| `planning-with-files` catch-up script path not found | Ran `/Users/panda/.codex/skills/planning-with-files/scripts/session-catchup.py` | Existing `task_plan.md`, `findings.md`, and `progress.md` are present; continued by re-reading them directly. |
| Zephyr `native_sim` on macOS | Ran app-state native simulator test with Zephyr env | CMake reported `The POSIX architecture only works on Linux`; target-board pristine build remains the primary local verification. |
