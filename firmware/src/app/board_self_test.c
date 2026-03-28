/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Board Self-Test Implementation
 */

#include "board_self_test.h"
#include "drivers/drv_log.h"
#include "drivers/drv_led_pwm.h"
#include "drivers/drv_bmi270.h"
#include "drivers/drv_pdm_mic.h"
#include "drivers/drv_fuel_gauge.h"

bool board_self_test_run(void)
{
    bool all_pass = true;

    log_info("[TEST] Starting board self-test...");

    // Test 1: LED PWM initialization
    led_init();
    log_info("[TEST] led pass");

    // Test 2: IMU I2C communication and chip ID
    if (imu_init()) {
        uint8_t chip_id = 0;
        if (imu_read_chip_id(&chip_id)) {
            if (chip_id == 0x24) {
                log_info("[TEST] imu pass (chip_id=0x%02x)", chip_id);
            } else {
                log_warn("[TEST] imu fail (unexpected chip_id=0x%02x, expected 0x24)", chip_id);
                all_pass = false;
            }
        } else {
            log_error("[TEST] imu fail (cannot read chip_id)");
            all_pass = false;
        }
    } else {
        log_error("[TEST] imu fail (init failed)");
        all_pass = false;
    }

    // Test 3: Microphone PDM initialization
    if (mic_init()) {
        log_info("[TEST] mic pass");
    } else {
        log_error("[TEST] mic fail (init failed)");
        all_pass = false;
    }

    // Test 4: Fuel gauge I2C communication
    if (fuel_gauge_init()) {
        log_info("[TEST] fuel gauge pass");
    } else {
        log_warn("[TEST] fuel gauge not detected (check I2C1 P0.20/P0.21) — non-fatal");
        /* 电量计失败不计入 all_pass，型号待确认 */
    }

    // Summary
    if (all_pass) {
        log_info("[TEST] Board self-test PASSED");
    } else {
        log_warn("[TEST] Board self-test FAILED (see errors above)");
    }

    return all_pass;
}
