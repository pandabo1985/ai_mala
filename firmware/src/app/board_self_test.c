/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Board Self-Test Implementation
 */

#include "board_self_test.h"
#include "drivers/drv_log.h"
#include "drivers/drv_pdm_mic.h"
#include "drivers/drv_fuel_gauge.h"

bool board_self_test_run(void)
{
    bool all_pass = true;

    log_info("[TEST] Starting board self-test...");

    // Test 1: Microphone PDM initialization
    if (mic_init()) {
        log_info("[TEST] mic pass");
    } else {
        log_error("[TEST] mic fail (init failed)");
        all_pass = false;
    }

    // Test 2: Fuel gauge I2C communication
    if (fuel_gauge_init()) {
        log_info("[TEST] fuel gauge pass");
    } else {
        log_warn("[TEST] fuel gauge not detected (check I2C_1 P1.08/P1.07) - non-fatal");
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
