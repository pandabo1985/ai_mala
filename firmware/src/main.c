/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Firmware - Main Entry Point
 */

#include <zephyr/kernel.h>
#include "board/board_config.h"
#include "drivers/drv_log.h"
#include "app/board_self_test.h"
#include "app/app_state_machine.h"
#include "services/light_service.h"

int main(void)
{
    board_init();
    drv_log_init();

    // Run board self-test
    bool test_passed = board_self_test_run();
    if (!test_passed) {
        log_warn("[BOOT] Self-test failed, continuing for debug...");
    }

    app_init();

    while (1) {
        app_tick_10ms();
        light_service_tick();
        k_msleep(10);
    }

    return 0;
}
