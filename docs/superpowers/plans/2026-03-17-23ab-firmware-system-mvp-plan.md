# 23AB Firmware System MVP Implementation Plan

> **For agentic workers:** REQUIRED: Use superpowers:subagent-driven-development (if subagents available) or superpowers:executing-plans to implement this plan. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a board-adaptable firmware MVP for the 23AB bead that runs `double tap -> confirm rotation -> 10s recording -> RMS light feedback -> export logs/data summary` on the target nRF52840 board.

**Architecture:** Create a new standalone firmware app using `board -> drivers -> services -> app` layering. Keep board-specific code isolated in board and driver files, then implement state-machine and DSP logic with host-side unit tests plus on-device smoke tests.

**Tech Stack:** Nordic nRF Connect SDK (Zephyr), C, Ztest/native_sim for host-side tests, RTT/UART logging, PWM LED control, BMI270 IMU, PDM microphone.

---

## Assumptions

- Hardware team provides `schematic + pinmap + BOM key parts + debug header info`.
- If the hardware team already fixed the SDK version or board support package, that overrides this plan.
- This workspace is not currently a git repository, so `git commit` steps should be executed only after the code is moved into a real repo or `.git` is initialized.

## File Structure Map

### Firmware app root

- Create: `firmware/CMakeLists.txt` — App entry CMake
- Create: `firmware/prj.conf` — Kconfig options for logging, PWM, I2C/SPI, PDM, tests
- Create: `firmware/README.md` — Local build/flash/test instructions
- Create: `firmware/src/main.c` — Main init and scheduler loop

### Board support

- Create: `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840.dts` — Board device tree
- Create: `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840_defconfig` — Board defaults
- Create: `firmware/boards/arm/23ab_nrf52840/board.cmake` — Flash/debug hooks if needed
- Create: `firmware/src/board/board_config.h` — Board config types
- Create: `firmware/src/board/board_config.c` — Pin mapping and board init

### Drivers

- Create: `firmware/src/drivers/drv_log.h`
- Create: `firmware/src/drivers/drv_log.c`
- Create: `firmware/src/drivers/drv_led_pwm.h`
- Create: `firmware/src/drivers/drv_led_pwm.c`
- Create: `firmware/src/drivers/drv_bmi270.h`
- Create: `firmware/src/drivers/drv_bmi270.c`
- Create: `firmware/src/drivers/drv_pdm_mic.h`
- Create: `firmware/src/drivers/drv_pdm_mic.c`

### Services

- Create: `firmware/src/services/motion_service.h`
- Create: `firmware/src/services/motion_service.c`
- Create: `firmware/src/services/audio_service.h`
- Create: `firmware/src/services/audio_service.c`
- Create: `firmware/src/services/rms_service.h`
- Create: `firmware/src/services/rms_service.c`
- Create: `firmware/src/services/light_service.h`
- Create: `firmware/src/services/light_service.c`
- Create: `firmware/src/services/export_service.h`
- Create: `firmware/src/services/export_service.c`

### App logic

- Create: `firmware/src/app/app_state_machine.h`
- Create: `firmware/src/app/app_state_machine.c`

### Host-side tests

- Create: `firmware/tests/unit/rms_service/CMakeLists.txt`
- Create: `firmware/tests/unit/rms_service/prj.conf`
- Create: `firmware/tests/unit/rms_service/src/test_rms_service.c`
- Create: `firmware/tests/unit/motion_service/CMakeLists.txt`
- Create: `firmware/tests/unit/motion_service/prj.conf`
- Create: `firmware/tests/unit/motion_service/src/test_motion_service.c`
- Create: `firmware/tests/unit/app_state_machine/CMakeLists.txt`
- Create: `firmware/tests/unit/app_state_machine/prj.conf`
- Create: `firmware/tests/unit/app_state_machine/src/test_app_state_machine.c`

### Board smoke-test helpers

- Create: `firmware/src/app/board_self_test.c`
- Create: `firmware/src/app/board_self_test.h`

## Task 1: Scaffold the firmware app

**Files:**
- Create: `firmware/CMakeLists.txt`
- Create: `firmware/prj.conf`
- Create: `firmware/README.md`
- Create: `firmware/src/main.c`

- [ ] **Step 1: Write the failing smoke expectation**

Define the initial expected boot behavior in `firmware/README.md`:

```text
Expected boot log:
[BOOT] 23AB firmware start
[BOOT] board init ok
[BOOT] app init ok
```

- [ ] **Step 2: Run the empty build and confirm nothing exists yet**

Run: `west build -b native_sim firmware -p always`
Expected: FAIL because `firmware/` app files do not exist yet.

- [ ] **Step 3: Create the minimal app skeleton**

`firmware/src/main.c`

```c
#include <zephyr/kernel.h>
#include "board/board_config.h"
#include "drivers/drv_log.h"
#include "app/app_state_machine.h"
#include "services/light_service.h"

int main(void)
{
    board_init();
    log_init();
    app_init();

    while (1) {
        app_tick_10ms();
        light_service_tick();
        k_msleep(10);
    }

    return 0;
}
```

- [ ] **Step 4: Add minimal build files**

Enable only the features needed to compile the shell app first: logging, kernel, PWM placeholder, I2C placeholder.

- [ ] **Step 5: Build the app**

Run: `west build -b native_sim firmware -p always`
Expected: PASS or fail only on not-yet-created headers from later tasks.

## Task 2: Add board support and logging

**Files:**
- Create: `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840.dts`
- Create: `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840_defconfig`
- Create: `firmware/src/board/board_config.h`
- Create: `firmware/src/board/board_config.c`
- Create: `firmware/src/drivers/drv_log.h`
- Create: `firmware/src/drivers/drv_log.c`

- [ ] **Step 1: Write board config types first**

`firmware/src/board/board_config.h`

```c
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t led_r_pin;
    uint32_t led_g_pin;
    uint32_t led_b_pin;
    uint32_t imu_scl_pin;
    uint32_t imu_sda_pin;
    uint32_t imu_int_pin;
    uint32_t mic_clk_pin;
    uint32_t mic_data_pin;
    bool use_rtt_log;
} board_config_t;

void board_init(void);
const board_config_t *board_get_config(void);
```

- [ ] **Step 2: Add startup logging wrapper**

`firmware/src/drivers/drv_log.h`

```c
#pragma once
void log_init(void);
void log_info(const char *fmt, ...);
void log_warn(const char *fmt, ...);
void log_error(const char *fmt, ...);
```

- [ ] **Step 3: Implement minimal board init and log init**

Populate `board_config.c` with placeholder pin constants that will later be replaced from pinmap.

- [ ] **Step 4: Build for target board**

Run: `west build -b 23ab_nrf52840 firmware -p always`
Expected: PASS to compile, even if drivers are still stubbed.

- [ ] **Step 5: Flash and verify boot log on hardware**

Run: `west flash`
Expected: board boots and prints the three boot lines over RTT/UART.

## Task 3: Add LED driver and light service

**Files:**
- Create: `firmware/src/drivers/drv_led_pwm.h`
- Create: `firmware/src/drivers/drv_led_pwm.c`
- Create: `firmware/src/services/light_service.h`
- Create: `firmware/src/services/light_service.c`

- [ ] **Step 1: Write the failing light-service unit test**

`firmware/tests/unit/app_state_machine/src/test_app_state_machine.c` will later expect `LIGHT_BREATH` at idle and `LIGHT_RMS_RESONANCE` at recording.

```c
zassert_equal(light_service_get_mode(), LIGHT_BREATH, NULL);
```

- [ ] **Step 2: Run the light-related test target**

Run: `west build -b native_sim firmware/tests/unit/app_state_machine -p always && west build -t run`
Expected: FAIL because light service does not exist yet.

- [ ] **Step 3: Create minimal LED driver**

`firmware/src/drivers/drv_led_pwm.h`

```c
#pragma once
#include <stdint.h>

void led_init(void);
void led_set_rgb(uint8_t r, uint8_t g, uint8_t b);
void led_set_brightness(uint8_t brightness);
void led_off(void);
```

- [ ] **Step 4: Create light service modes**

`firmware/src/services/light_service.h`

```c
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    LIGHT_OFF,
    LIGHT_BREATH,
    LIGHT_FLASH_WHITE,
    LIGHT_RMS_RESONANCE,
    LIGHT_FINISH_FADE,
} light_mode_t;

void light_service_init(void);
void light_service_tick(void);
void light_set_mode(light_mode_t mode);
light_mode_t light_service_get_mode(void);
void light_update_resonance(uint8_t brightness);
void light_flash_white(uint32_t duration_ms);
void light_finish_and_fadeout(void);
bool light_finish_done(void);
```

- [ ] **Step 5: Re-run the unit test**

Run: `west build -b native_sim firmware/tests/unit/app_state_machine -p always && west build -t run`
Expected: PASS for mode-related checks.

- [ ] **Step 6: Flash and verify LED breath mode**

Run: `west flash`
Expected: LED shows a visible idle effect.

## Task 4: Add RMS service with host-side tests

**Files:**
- Create: `firmware/src/services/rms_service.h`
- Create: `firmware/src/services/rms_service.c`
- Create: `firmware/tests/unit/rms_service/CMakeLists.txt`
- Create: `firmware/tests/unit/rms_service/prj.conf`
- Create: `firmware/tests/unit/rms_service/src/test_rms_service.c`

- [ ] **Step 1: Write the failing RMS tests**

`firmware/tests/unit/rms_service/src/test_rms_service.c`

```c
ZTEST(rms_service, test_zero_signal_returns_zero)
{
    int16_t pcm[4] = {0, 0, 0, 0};
    zassert_equal((int)rms_compute(pcm, 4), 0, NULL);
}

ZTEST(rms_service, test_constant_signal_maps_to_nonzero_brightness)
{
    int16_t pcm[4] = {1000, 1000, 1000, 1000};
    float rms = rms_compute(pcm, 4);
    zassert_true(rms_to_brightness(rms) > 0, NULL);
}
```

- [ ] **Step 2: Run the RMS test target**

Run: `west build -b native_sim firmware/tests/unit/rms_service -p always && west build -t run`
Expected: FAIL because the RMS service does not exist yet.

- [ ] **Step 3: Implement minimal RMS logic**

`firmware/src/services/rms_service.c`

```c
float rms_compute(int16_t *pcm, uint16_t samples)
{
    float sum = 0.0f;
    for (uint16_t index = 0; index < samples; index++) {
        float x = (float)pcm[index];
        sum += x * x;
    }
    return samples == 0 ? 0.0f : sqrtf(sum / samples);
}
```

Add `rms_lowpass()` and `rms_to_brightness()` with simple clamped mapping.

- [ ] **Step 4: Re-run the RMS tests**

Run: `west build -b native_sim firmware/tests/unit/rms_service -p always && west build -t run`
Expected: PASS.

## Task 5: Add app state machine with fake drivers first

**Files:**
- Create: `firmware/src/app/app_state_machine.h`
- Create: `firmware/src/app/app_state_machine.c`
- Create: `firmware/tests/unit/app_state_machine/CMakeLists.txt`
- Create: `firmware/tests/unit/app_state_machine/prj.conf`
- Create: `firmware/tests/unit/app_state_machine/src/test_app_state_machine.c`

- [ ] **Step 1: Write the failing state transition tests**

`firmware/tests/unit/app_state_machine/src/test_app_state_machine.c`

```c
ZTEST(app_state_machine, test_idle_to_confirm_on_double_tap)
{
    fake_motion_set_double_tap(true);
    app_init();
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW, NULL);
}

ZTEST(app_state_machine, test_confirm_to_recording_on_45_degree_rotation)
{
    app_init();
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    fake_motion_set_delta_angle(50.0f);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_RECORDING, NULL);
}
```

- [ ] **Step 2: Run the state-machine tests**

Run: `west build -b native_sim firmware/tests/unit/app_state_machine -p always && west build -t run`
Expected: FAIL because app state machine is missing.

- [ ] **Step 3: Implement the enum, context, and transitions**

Use this minimum context:

```c
typedef struct {
    app_state_t state;
    uint32_t state_enter_ms;
    float integrated_angle_deg;
} app_ctx_t;
```

Implement these transitions only:
- `APP_IDLE -> APP_CONFIRM_WINDOW`
- `APP_CONFIRM_WINDOW -> APP_RECORDING`
- `APP_CONFIRM_WINDOW -> APP_IDLE`
- `APP_RECORDING -> APP_FINISHING`
- `APP_FINISHING -> APP_EXPORT`
- `APP_EXPORT -> APP_IDLE`

- [ ] **Step 4: Re-run the state-machine tests**

Run: `west build -b native_sim firmware/tests/unit/app_state_machine -p always && west build -t run`
Expected: PASS.

- [ ] **Step 5: Flash and verify fake-flow demo**

Expected device demo: a button or compiled fake event triggers the full state flow and visible LED transitions.

## Task 6: Add BMI270 driver and motion service

**Files:**
- Create: `firmware/src/drivers/drv_bmi270.h`
- Create: `firmware/src/drivers/drv_bmi270.c`
- Create: `firmware/src/services/motion_service.h`
- Create: `firmware/src/services/motion_service.c`
- Create: `firmware/tests/unit/motion_service/CMakeLists.txt`
- Create: `firmware/tests/unit/motion_service/prj.conf`
- Create: `firmware/tests/unit/motion_service/src/test_motion_service.c`

- [ ] **Step 1: Write the failing motion-service tests**

`firmware/tests/unit/motion_service/src/test_motion_service.c`

```c
ZTEST(motion_service, test_delta_angle_matches_gyro_sample)
{
    fake_imu_set_gyro_z(100.0f);
    motion_service_update();
    zassert_true(motion_get_delta_angle_deg() > 0.0f, NULL);
}

ZTEST(motion_service, test_reverse_rotation_detected)
{
    fake_imu_set_gyro_z(100.0f);
    motion_service_update();
    fake_imu_set_gyro_z(-100.0f);
    motion_service_update();
    zassert_true(motion_has_reverse_rotation(), NULL);
}
```

- [ ] **Step 2: Run the motion test target**

Run: `west build -b native_sim firmware/tests/unit/motion_service -p always && west build -t run`
Expected: FAIL because motion service is missing.

- [ ] **Step 3: Implement the BMI270 stub + real driver wrapper**

`firmware/src/drivers/drv_bmi270.h`

```c
#pragma once
#include <stdbool.h>
#include <stdint.h>

bool imu_init(void);
bool imu_read_chip_id(uint8_t *chip_id);
bool imu_read_gyro(float *gx, float *gy, float *gz);
bool imu_is_double_tap(void);
```

- [ ] **Step 4: Implement the motion service**

Use a fixed `dt = 0.01f` first, then refine once actual timer cadence is proven.

- [ ] **Step 5: Re-run the unit tests**

Run: `west build -b native_sim firmware/tests/unit/motion_service -p always && west build -t run`
Expected: PASS.

- [ ] **Step 6: Flash and run IMU smoke test**

Expected logs:

```text
[IMU] chip id ok
[IMU] gyro stream ok
```

- [ ] **Step 7: Replace fake double-tap with board input or real BMI270 event**

Keep a compile-time fallback to fake mode for debugging.

## Task 7: Add PDM mic driver and audio service

**Files:**
- Create: `firmware/src/drivers/drv_pdm_mic.h`
- Create: `firmware/src/drivers/drv_pdm_mic.c`
- Create: `firmware/src/services/audio_service.h`
- Create: `firmware/src/services/audio_service.c`

- [ ] **Step 1: Write the failing audio-service smoke expectation**

Document expected behavior in `firmware/README.md`:

```text
Recording start -> 50 ms frames arrive -> 10 s timeout -> summary exported
```

- [ ] **Step 2: Build with empty audio service and confirm missing symbols**

Run: `west build -b 23ab_nrf52840 firmware -p always`
Expected: FAIL because audio functions are not implemented yet.

- [ ] **Step 3: Add mic driver interface**

`firmware/src/drivers/drv_pdm_mic.h`

```c
#pragma once
#include <stdbool.h>
#include <stdint.h>

bool mic_init(void);
bool mic_start(void);
void mic_stop(void);
bool mic_has_frame(void);
bool mic_get_frame(int16_t **pcm, uint16_t *samples);
```

- [ ] **Step 4: Implement audio service with double-buffer control**

Requirements:
- `8 kHz`
- `16-bit mono`
- `400 samples per 50 ms frame`
- `10 s total duration`

- [ ] **Step 5: Flash and verify short-recording first**

Temporarily set record time to `2000 ms`.
Expected: repeated frame-ready logs and a clean stop.

- [ ] **Step 6: Extend to 10 s and verify memory budget**

Expected: device still runs stably, and summary reports the full duration.

## Task 8: Integrate RMS feedback and export service

**Files:**
- Create: `firmware/src/services/export_service.h`
- Create: `firmware/src/services/export_service.c`
- Modify: `firmware/src/app/app_state_machine.c`
- Modify: `firmware/src/services/light_service.c`
- Modify: `firmware/src/services/audio_service.c`

- [ ] **Step 1: Write the failing integration expectation**

Expected runtime sequence:

```text
[APP] idle
[APP] confirm
[APP] recording
[RMS] 12
[RMS] 38
[RMS] 05
[APP] finishing
[APP] export
```

- [ ] **Step 2: Add export service interface**

```c
#pragma once
#include <stdint.h>

void export_service_init(void);
void export_push_rms(float rms);
void export_mark_event(const char *event_name);
void export_audio_summary(uint32_t bytes, uint32_t duration_ms);
void export_flush(void);
bool export_done(void);
```

- [ ] **Step 3: Wire audio -> rms -> light -> export in `APP_RECORDING`**

Core logic:

```c
if (audio_has_new_frame()) {
    int16_t *pcm = NULL;
    uint16_t samples = 0;
    audio_get_frame(&pcm, &samples);

    float rms = rms_compute(pcm, samples);
    float smooth_rms = rms_lowpass(rms);
    uint8_t brightness = rms_to_brightness(smooth_rms);

    light_update_resonance(brightness);
    export_push_rms(smooth_rms);
}
```

- [ ] **Step 4: Flash and verify visible RMS response**

Expected: speaking louder clearly increases LED brightness.

- [ ] **Step 5: Verify end-of-record fade and export summary**

Expected logs:

```text
[APP] finishing
[EXPORT] bytes=160000 duration_ms=10000
```

## Task 9: Add board self-test and bring-up checklist

**Files:**
- Create: `firmware/src/app/board_self_test.h`
- Create: `firmware/src/app/board_self_test.c`
- Modify: `firmware/src/main.c`
- Modify: `firmware/README.md`

- [ ] **Step 1: Define the self-test entry points**

```c
bool board_self_test_run(void);
```

- [ ] **Step 2: Implement the checks**

Checks should report PASS/FAIL for:
- LED init
- IMU chip ID
- microphone init
- log transport availability

- [ ] **Step 3: Run the board self-test on first boot**

Expected logs:

```text
[TEST] led pass
[TEST] imu pass
[TEST] mic pass
```

- [ ] **Step 4: Document the bring-up checklist**

Add a one-page procedure in `firmware/README.md` for Day 1 board validation.

## Task 10: Final verification and documentation handoff

**Files:**
- Modify: `firmware/README.md`
- Modify: `docs/superpowers/specs/2026-03-17-23ab-device-firmware-mvp-design.md`
- Create: `docs/superpowers/plans/bringup-checklist-23ab.md`

- [ ] **Step 1: Run host-side unit tests**

Run:
- `west build -b native_sim firmware/tests/unit/rms_service -p always && west build -t run`
- `west build -b native_sim firmware/tests/unit/motion_service -p always && west build -t run`
- `west build -b native_sim firmware/tests/unit/app_state_machine -p always && west build -t run`

Expected: PASS.

- [ ] **Step 2: Run target firmware build**

Run: `west build -b 23ab_nrf52840 firmware -p always`
Expected: PASS.

- [ ] **Step 3: Run on-device acceptance test**

Acceptance checklist:
- board boots reliably 3 times
- IMU reads correctly
- double tap or fake trigger enters confirm state
- 45° rotation enters recording
- 10 s recording completes
- LED responds to voice level
- finishing fade completes
- export summary appears

- [ ] **Step 4: Update docs for the next engineer**

Document:
- required hardware files from the hardware team
- exact build and flash commands
- fake-mode compile flag
- known risks and TODOs deferred beyond MVP

- [ ] **Step 5: Commit when inside a real repository**

```bash
git add firmware docs/superpowers/specs/2026-03-17-23ab-device-firmware-mvp-design.md docs/superpowers/plans/bringup-checklist-23ab.md docs/superpowers/plans/2026-03-17-23ab-firmware-system-mvp-plan.md
git commit -m "plan: add 23ab firmware MVP implementation plan"
```

## Verification Strategy

- Prefer host-side tests for `rms_service`, `motion_service`, and `app_state_machine`.
- Prefer on-device smoke tests for board init, LED, IMU ID, microphone frame capture, and end-to-end timing.
- Keep a compile-time fake mode so upper layers can be debugged before real sensors are stable.

## Risks to Watch During Execution

- Pinmap mismatch between schematic and delivered board
- PDM clock/data routing errors
- BMI270 bus configuration mismatch
- RAM budget issues during 10 s audio capture
- Tight coupling between app logic and driver implementation

## Done Criteria

This plan is complete when all of the following are true:

- Host-side tests pass for RMS, motion, and app state machine
- Target board builds cleanly
- Board self-test passes on real hardware
- End-to-end MVP flow runs on hardware with visible RMS light feedback
- Bring-up and execution docs are clear enough for a second engineer to repeat the process
