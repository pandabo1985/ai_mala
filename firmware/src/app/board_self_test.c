/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Board Self-Test Implementation
 */

#include "board_self_test.h"
#include "drivers/drv_log.h"
#include "drivers/drv_led_strip.h"
#include "drivers/drv_bmi1720.h"
#include "drivers/drv_pdm_mic.h"
#include "drivers/drv_fuel_gauge.h"
#include "drivers/drv_nfc.h"
#include "drivers/drv_charger.h"
#include "drivers/drv_wireless_charger.h"

static bool log_probe_result(const char *name, bool passed)
{
    if (passed) {
        log_info("[TEST] %s pass", name);
    } else {
        log_warn("[TEST] %s needs bring-up attention", name);
    }

    return passed;
}

bool board_self_test_run(void)
{
    bool diagnostics_ok = true;

    log_info("[TEST] Starting board self-test...");

    /* LED init is write-only on 23AB_02; visual/waveform validation is manual. */
    led_init();
    led_off();
    log_info("[TEST] led init issued (verify P1.12 DIN on hardware)");

    if (imu_init()) {
        uint8_t chip_id = 0;
        if (imu_read_chip_id(&chip_id)) {
            log_info("[TEST] imu chip id: 0x%02X", chip_id);
        }
        diagnostics_ok &= log_probe_result("imu", true);
    } else {
        diagnostics_ok &= log_probe_result("imu", false);
    }

    diagnostics_ok &= log_probe_result("mic", mic_init());
    diagnostics_ok &= log_probe_result("nfc", nfc_init());
    diagnostics_ok &= log_probe_result("charger", charger_init());
    diagnostics_ok &= log_probe_result("wireless", wireless_charger_init());

    /* LP6248 is intentionally non-fatal until the official register map is confirmed. */
    if (fuel_gauge_init()) {
        log_info("[TEST] fuel gauge pass");
    } else {
        log_warn("[TEST] fuel gauge not detected (check I2C_1 P1.08/P1.07) - non-fatal");
        /* 电量计失败不计入 diagnostics_ok，型号和寄存器表待确认 */
    }

    if (diagnostics_ok) {
        log_info("[TEST] Board self-test probes complete");
    } else {
        log_warn("[TEST] Board self-test found bring-up issues (see warnings above)");
    }

    return diagnostics_ok;
}
