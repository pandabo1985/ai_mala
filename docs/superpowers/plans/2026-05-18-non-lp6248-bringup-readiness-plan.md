# Non-LP6248 Bring-Up Readiness Implementation Plan

> **For agentic workers:** REQUIRED: Use superpowers:subagent-driven-development (if subagents available) or superpowers:executing-plans to implement this plan. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make every non-LP6248 module ready for real-device integration testing without pretending hardware validation has already happened.

**Architecture:** Add a static readiness test that captures stale assumptions and boot-gating requirements, then make surgical firmware/docs updates. Keep LP6248 register validation explicitly out of scope and non-fatal.

**Tech Stack:** Zephyr Kconfig/C, Python static checks, existing CB23 nRF54L15 build wrapper.

---

### Task 1: Static Readiness Guard

**Files:**
- Create: `firmware/tests/static/test_non_lp6248_bringup_readiness.py`

- [ ] Add checks for strict boot Kconfig, non-blocking main behavior, expanded self-test coverage, and no active BMI270/PWM stale references.
- [ ] Run the new static test and confirm it fails before implementation.

### Task 2: Firmware Bring-Up Behavior

**Files:**
- Modify: `firmware/Kconfig`
- Modify: `firmware/src/main.c`
- Modify: `firmware/src/app/board_self_test.c`
- Modify: `firmware/src/app/board_self_test.h`
- Modify: `firmware/src/services/motion_service.h`

- [ ] Add `CONFIG_BRINGUP_STRICT_BOOT`, default off.
- [ ] Make self-test and app-init failures non-blocking by default and strict only when the Kconfig is enabled.
- [ ] Expand self-test to probe LED, IMU, PDM, NFC, charger, and wireless charger; keep LP6248 non-fatal.
- [ ] Remove stale BMI270/PWM comments from active headers.

### Task 3: Test Target Hygiene

**Files:**
- Modify: `firmware/tests/unit/motion_service/CMakeLists.txt`
- Modify: `firmware/tests/unit/motion_service/prj.conf`
- Modify: `firmware/tests/unit/motion_service/src/test_motion_service.c`
- Modify: `firmware/tests/unit/app_state_machine/CMakeLists.txt`
- Modify: `firmware/tests/unit/app_state_machine/prj.conf`

- [ ] Replace stale driver/config names with current BMI1720/LED strip terminology or test stubs.
- [ ] Adjust comments for the current hardware.

### Task 4: Verification And Report

**Files:**
- Create: `docs/非LP6248真机联调准入Review_2026-05-18.md`
- Update: `progress.md`, `findings.md`, `task_plan.md` as needed.

- [ ] Run static checks.
- [ ] Run `./build.sh --pristine`.
- [ ] Document the remaining true hardware-validation steps.
