# CB23 nRF54L15 Bring-Up Implementation Plan

> **For agentic workers:** REQUIRED: Use superpowers:subagent-driven-development (if subagents available) or superpowers:executing-plans to implement this plan. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build two safe bring-up firmware profiles for the second-revision CB23 nRF54L15 PCBA so the team can guarantee flash + boot + logging first, then optionally probe IMU, fuel gauge, microphone, and LED without crashing the board.

**Architecture:** Keep business logic out of the first hardware session by splitting bring-up into a minimal boot path and a diagnostic path. Route both profiles through small, explicit bring-up modules so `main.c` stops hard-coding app-state-machine startup, and make every probe log success/failure while keeping the main loop alive.

**Tech Stack:** C, Zephyr RTOS, nRF Connect SDK, Devicetree board config, ztest/native_sim unit tests, J-Link/RTT or UART logging

---

## File Structure

### Existing files to modify

- `firmware/src/main.c`
  Responsibility: select runtime mode and keep the main loop minimal during bring-up.
- `firmware/src/app/board_self_test.c`
  Responsibility: stop using stale BMI270/PWM assumptions and become a non-fatal diagnostic probe runner for nRF54L15 hardware.
- `firmware/src/app/board_self_test.h`
  Responsibility: expose the updated diagnostic interface and naming.
- `firmware/src/board/board_config.c`
  Responsibility: align comments and board metadata with the second-revision nRF54L15 pin map.
- `firmware/src/board/board_config.h`
  Responsibility: describe the new board metadata without first-revision RGB PWM assumptions.
- `firmware/prj.conf`
  Responsibility: define build-time switches for minimal bring-up vs diagnostic bring-up.
- `firmware/CMakeLists.txt`
  Responsibility: include any new bring-up support source files.
- `firmware/README.md`
  Responsibility: replace nRF52840-era bring-up instructions with the nRF54L15 dual-profile flow.
- `firmware/tests/unit/app_state_machine/CMakeLists.txt`
  Responsibility: stop referencing removed PWM driver names.
- `firmware/tests/unit/app_state_machine/prj.conf`
  Responsibility: align test config with current LED driver options.
- `firmware/tests/unit/motion_service/CMakeLists.txt`
  Responsibility: stop referencing removed BMI270 driver names.
- `firmware/tests/unit/motion_service/prj.conf`
  Responsibility: use the BMI1720 fake config symbol.

### New files to create

- `firmware/src/app/bringup_mode.h`
  Responsibility: declare the runtime bring-up mode enum and helper API.
- `firmware/src/app/bringup_mode.c`
  Responsibility: resolve compile-time config into `BRINGUP_MODE_MIN`, `BRINGUP_MODE_DIAG`, or normal app mode.
- `firmware/src/app/bringup_runner.h`
  Responsibility: define the minimal bring-up lifecycle API used by `main.c`.
- `firmware/src/app/bringup_runner.c`
  Responsibility: own banner logging, heartbeat timing, and optional delayed probe execution.
- `firmware/tests/unit/bringup_runner/CMakeLists.txt`
  Responsibility: build a native_sim test target for bring-up mode selection and heartbeat/diag behavior.
- `firmware/tests/unit/bringup_runner/prj.conf`
  Responsibility: enable ztest and any fake configs needed by the bring-up tests.
- `firmware/tests/unit/bringup_runner/src/test_bringup_runner.c`
  Responsibility: verify minimal mode never triggers probes and diagnostic mode keeps running after probe failures.

## Implementation Notes

- Treat `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.dts` as the pin-map source of truth for second-revision hardware.
- Do not delete the business application path. Gate it behind a bring-up mode switch so the project can still return to app-state-machine execution after the hardware session.
- Keep diagnostic probes non-blocking and non-fatal. A failed IMU or LED test must not stop heartbeat logs.
- Prefer TDD at the module level. Native unit tests cannot prove J-Link flashing, but they can prove mode routing, diagnostic ordering, and “keep running on failure” behavior.

### Task 1: Split runtime into explicit bring-up modes

**Files:**
- Create: `firmware/src/app/bringup_mode.h`
- Create: `firmware/src/app/bringup_mode.c`
- Create: `firmware/src/app/bringup_runner.h`
- Create: `firmware/src/app/bringup_runner.c`
- Modify: `firmware/src/main.c`
- Modify: `firmware/prj.conf`
- Modify: `firmware/CMakeLists.txt`
- Test: `firmware/tests/unit/bringup_runner/src/test_bringup_runner.c`

- [ ] **Step 1: Write the failing test for bring-up mode selection**

```c
ZTEST(bringup_runner, test_min_mode_skips_diag_work)
{
    bringup_runner_reset();
    bringup_runner_init(BRINGUP_MODE_MIN);

    for (int i = 0; i < 200; ++i) {
        bringup_runner_tick_10ms();
    }

    zassert_equal(bringup_runner_diag_attempts(), 0, NULL);
    zassert_true(bringup_runner_heartbeat_count() >= 2, NULL);
}
```

- [ ] **Step 2: Run the new test target to verify it fails**

Run:

```bash
west build -b native_sim firmware/tests/unit/bringup_runner -t run
```

Expected:

- Build fails because `bringup_runner` files and symbols do not exist yet.

- [ ] **Step 3: Add the bring-up mode and runner modules**

Implementation shape:

```c
typedef enum {
    BRINGUP_MODE_APP = 0,
    BRINGUP_MODE_MIN,
    BRINGUP_MODE_DIAG,
} bringup_mode_t;

void bringup_runner_tick_10ms(void)
{
    heartbeat_elapsed_ms += 10U;
    if (heartbeat_elapsed_ms >= 1000U) {
        log_info("[BRINGUP] loop alive (%u)", ++heartbeat_count);
        heartbeat_elapsed_ms = 0U;
    }

    if (mode == BRINGUP_MODE_DIAG && !diag_started && heartbeat_count >= 1U) {
        diag_started = true;
        board_self_test_run();
    }
}
```

- [ ] **Step 4: Wire `main.c` to use bring-up routing**

Target shape:

```c
int main(void)
{
    board_init();
    log_init();

    bringup_runner_init(bringup_mode_current());

    while (1) {
        if (bringup_mode_is_app()) {
            app_tick_10ms();
            light_service_tick();
        } else {
            bringup_runner_tick_10ms();
        }
        k_msleep(10);
    }
}
```

- [ ] **Step 5: Run the bring-up unit test again**

Run:

```bash
west build -b native_sim firmware/tests/unit/bringup_runner -t run
```

Expected:

- `test_min_mode_skips_diag_work` passes.

- [ ] **Step 6: Build the firmware target for nRF54L15**

Run:

```bash
west build -p always -b cb23_nrf54l15 firmware
```

Expected:

- Successful configure/generate/build, or a concrete SDK/toolchain error instead of compile errors from missing symbols.

- [ ] **Step 7: Commit**

```bash
git add firmware/src/main.c firmware/prj.conf firmware/CMakeLists.txt firmware/src/app/bringup_mode.* firmware/src/app/bringup_runner.* firmware/tests/unit/bringup_runner
git commit -m "feat: add nrf54l15 bring-up runtime modes"
```

### Task 2: Convert board self-test into a non-fatal diagnostic probe runner

**Files:**
- Modify: `firmware/src/app/board_self_test.c`
- Modify: `firmware/src/app/board_self_test.h`
- Modify: `firmware/src/board/board_config.c`
- Modify: `firmware/src/board/board_config.h`
- Test: `firmware/tests/unit/bringup_runner/src/test_bringup_runner.c`

- [ ] **Step 1: Write the failing test for non-fatal diagnostic behavior**

```c
ZTEST(bringup_runner, test_diag_mode_continues_after_probe_failure)
{
    board_self_test_fake_set_results(false, false, false, false);
    bringup_runner_reset();
    bringup_runner_init(BRINGUP_MODE_DIAG);

    for (int i = 0; i < 250; ++i) {
        bringup_runner_tick_10ms();
    }

    zassert_true(bringup_runner_diag_attempts() >= 1, NULL);
    zassert_true(bringup_runner_heartbeat_count() >= 2, NULL);
}
```

- [ ] **Step 2: Run the bring-up test target to verify it fails**

Run:

```bash
west build -b native_sim firmware/tests/unit/bringup_runner -t run
```

Expected:

- Failure because fake probe hooks or non-fatal diag flow are not implemented yet.

- [ ] **Step 3: Update `board_self_test.c` to match nRF54L15 hardware**

Replace stale assumptions with nRF54L15-safe logging:

```c
log_info("[DIAG] imu probe start");
if (imu_init() && imu_read_chip_id(&chip_id) && chip_id == 0x1B) {
    log_info("[DIAG] imu probe pass (chip_id=0x%02x)", chip_id);
} else {
    log_warn("[DIAG] imu probe fail");
    all_pass = false;
}
```

Rules:

- Use `drv_led_strip.h`, not removed PWM headers.
- Expect BMI1720 chip ID `0x1B`, not BMI270 `0x24`.
- Update fuel-gauge comments away from first-revision `P0.20/P0.21`.
- Return a summary bool, but never block the runner from continuing.

- [ ] **Step 4: Align board metadata with revision-2 documentation**

Update comments and struct naming so they do not claim first-revision RGB PWM pins:

```c
/*
 * Revision-2 board summary:
 * - LED DIN: P0.04 (temporary until PCB confirmation)
 * - IMU I2C0: P2.01/P2.05
 * - Fuel I2C1: P1.08/P1.07
 * - PDM: P1.06/P2.10
 */
```

- [ ] **Step 5: Run the bring-up unit test again**

Run:

```bash
west build -b native_sim firmware/tests/unit/bringup_runner -t run
```

Expected:

- Diagnostic-mode tests pass and confirm heartbeat continues after probe failures.

- [ ] **Step 6: Build the firmware target again**

Run:

```bash
west build -p always -b cb23_nrf54l15 firmware
```

Expected:

- No compile errors from stale headers or stale board comments drifting into code.

- [ ] **Step 7: Commit**

```bash
git add firmware/src/app/board_self_test.* firmware/src/board/board_config.*
git commit -m "refactor: align bring-up diagnostics with nrf54l15 board"
```

### Task 3: Repair outdated unit-test scaffolding and config switches

**Files:**
- Modify: `firmware/tests/unit/app_state_machine/CMakeLists.txt`
- Modify: `firmware/tests/unit/app_state_machine/prj.conf`
- Modify: `firmware/tests/unit/motion_service/CMakeLists.txt`
- Modify: `firmware/tests/unit/motion_service/prj.conf`
- Modify: `firmware/src/services/motion_service.h`
- Modify: `firmware/README.md`

- [ ] **Step 1: Write a failing motion-service test build check**

Run:

```bash
west build -p always -b native_sim firmware/tests/unit/motion_service
```

Expected:

- Failure due to references to `drv_bmi270.c` or `CONFIG_BMI270_FAKE`.

- [ ] **Step 2: Update the motion-service test harness to BMI1720**

Target edits:

```cmake
target_sources(app PRIVATE
    ../../../src/services/motion_service.c
    ../../../src/drivers/drv_bmi1720.c
    src/test_motion_service.c
)
```

```conf
CONFIG_BMI1720_FAKE=y
```

- [ ] **Step 3: Update the app-state-machine test harness to LED strip naming**

Target edits:

```cmake
target_sources(app PRIVATE
    ../../../src/services/light_service.c
    ../../../src/drivers/drv_led_strip.c
    src/test_app_state_machine.c
)
```

If the test needs stubs because WS2812 APIs are too hardware-specific, add the smallest fake/stub inside the test target instead of reintroducing old PWM filenames.

- [ ] **Step 4: Run the legacy unit tests**

Run:

```bash
west build -p always -b native_sim firmware/tests/unit/motion_service -t run
west build -p always -b native_sim firmware/tests/unit/app_state_machine -t run
west build -p always -b native_sim firmware/tests/unit/rms_service -t run
```

Expected:

- All three unit test targets configure and run without references to removed driver files or symbols.

- [ ] **Step 5: Refresh stale documentation text**

Update `firmware/README.md` and any touched comments so they no longer claim:

- MCU is `nRF52840`
- LED driver is PWM RGB
- IMU is BMI270 with chip ID `0x24`

- [ ] **Step 6: Commit**

```bash
git add firmware/tests/unit/app_state_machine/CMakeLists.txt firmware/tests/unit/app_state_machine/prj.conf firmware/tests/unit/motion_service/CMakeLists.txt firmware/tests/unit/motion_service/prj.conf firmware/src/services/motion_service.h firmware/README.md
git commit -m "test: migrate unit scaffolding to nrf54l15 drivers"
```

### Task 4: Verify the two-profile bring-up flow and document the operator procedure

**Files:**
- Modify: `firmware/README.md`
- Modify: `docs/reference/03_固件开发工具使用指南.md`
- Optionally modify: `docs/superpowers/plans/2026-04-20-nrf54l15-migration-completion.md`

- [ ] **Step 1: Write down the exact build matrix before editing docs**

Required matrix:

```text
Profile A: bringup_min
- Build target: cb23_nrf54l15
- Expected runtime: boot banner + heartbeat only

Profile B: bringup_diag
- Build target: cb23_nrf54l15
- Expected runtime: boot banner + heartbeat + staged diag logs
```

- [ ] **Step 2: Add concrete build/flash commands to the docs**

Use exact commands such as:

```bash
west build -p always -b cb23_nrf54l15 firmware -- -DCONFIG_CB23_BRINGUP_MIN=y
west flash
```

```bash
west build -p always -b cb23_nrf54l15 firmware -- -DCONFIG_CB23_BRINGUP_DIAG=y
west flash
```

If the config symbols end up living in overlay files or extra `.conf` fragments, document the real command instead of the example above.

- [ ] **Step 3: Capture the expected operator-visible logs**

Document short, concrete expectations:

```text
[BOOT] board init ok
[BRINGUP] mode=min
[BRINGUP] loop alive (1)
```

```text
[BRINGUP] mode=diag
[DIAG] imu probe start
[DIAG] imu probe fail
[BRINGUP] loop alive (2)
```

- [ ] **Step 4: Re-run the final verification set**

Run:

```bash
west build -p always -b native_sim firmware/tests/unit/bringup_runner -t run
west build -p always -b native_sim firmware/tests/unit/motion_service -t run
west build -p always -b native_sim firmware/tests/unit/app_state_machine -t run
west build -p always -b native_sim firmware/tests/unit/rms_service -t run
west build -p always -b cb23_nrf54l15 firmware
```

Expected:

- All native unit tests pass.
- Firmware target builds successfully.
- If the nRF Connect SDK is unavailable, record the exact failing command and error in the task notes before stopping.

- [ ] **Step 5: Commit**

```bash
git add firmware/README.md docs/reference/03_固件开发工具使用指南.md
git commit -m "docs: add nrf54l15 bring-up operator flow"
```

## Handoff Notes

- Execute tasks in order. Later tasks assume the bring-up mode split already exists.
- Do not widen scope into BLE, OTA, cloud APIs, or production power optimization.
- If the second-revision LED DIN pin changes from `P0.04`, update the DTS and docs in the same commit that changes the assumption.
- If native_sim cannot cover a hardware-facing path, add the smallest fake seam needed for testability instead of skipping tests silently.
