/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Firmware - Main Entry Point
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/sys/reboot.h>
#include "board/board_config.h"
#include "drivers/drv_log.h"
#include "drivers/drv_led_strip.h"
#include "app/board_self_test.h"
#include "app/app_state_machine.h"
#include "services/light_service.h"

/* Watchdog device */
static const struct device *wdt = NULL;
static int wdt_channel_id = -1;

/* Safe mode: blink red LED */
static void enter_safe_mode(void)
{
    log_error("[BOOT] Entering safe mode");

    /* Blink red LED to indicate error */
    while (1) {
        /* TODO: Set LED to red when LED driver is available */
        k_msleep(500);
    }
}

/* Initialize watchdog */
static bool init_watchdog(void)
{
#if DT_NODE_EXISTS(DT_NODELABEL(wdt0))
    wdt = DEVICE_DT_GET(DT_NODELABEL(wdt0));
    if (!device_is_ready(wdt)) {
        log_error("[WDT] Watchdog device not ready");
        return false;
    }

    struct wdt_timeout_cfg wdt_config = {
        .flags = WDT_FLAG_RESET_SOC,
        .window.min = 0,
        .window.max = 5000,  /* 5 second timeout */
        .callback = NULL,
    };

    wdt_channel_id = wdt_install_timeout(wdt, &wdt_config);
    if (wdt_channel_id < 0) {
        log_error("[WDT] Failed to install watchdog timeout");
        return false;
    }

    if (wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG) < 0) {
        log_error("[WDT] Failed to setup watchdog");
        return false;
    }

    log_info("[WDT] Watchdog initialized (5s timeout)");
    return true;
#else
    log_warn("[WDT] Watchdog not available in device tree");
    return true;  /* Not an error if watchdog is not available */
#endif
}

int main(void)
{
    board_init();
    drv_log_init();

    /* Initialize watchdog */
    if (!init_watchdog()) {
        log_error("[BOOT] Watchdog init failed");
        /* Continue without watchdog */
    }

    /* Run board self-test */
    bool test_passed = board_self_test_run();
    if (!test_passed) {
        log_error("[BOOT] Self-test failed, entering safe mode");
        enter_safe_mode();
        return 1;
    }

    /* Initialize application */
    if (!app_init()) {
        log_error("[BOOT] App init failed, rebooting...");
        k_msleep(1000);
        sys_reboot(SYS_REBOOT_COLD);
    }

    /* LED test mode: Blink every 1 second for multimeter testing */
    log_info("[BOOT] Starting LED blink test - measure voltage on A3 pin");
    log_info("[BOOT] LED will toggle: 0V -> 3.3V -> 0V -> 3.3V ...");

    /* Main loop */
    uint32_t last_tick_time = k_uptime_get_32();
    uint32_t last_battery_check = 0;
    uint32_t last_led_toggle = 0;
    const uint32_t tick_interval_ms = 10;
    const uint32_t battery_check_interval_ms = 60000;  /* Check every 60s */
    const uint32_t led_toggle_interval_ms = 1000;      /* Toggle every 1s */

    while (1) {
        /* Feed watchdog */
        if (wdt != NULL && wdt_channel_id >= 0) {
            wdt_feed(wdt, wdt_channel_id);
        }

        /* Periodic battery check */
        uint32_t current_time = k_uptime_get_32();
        if (current_time - last_battery_check >= battery_check_interval_ms) {
            /* TODO: Add fuel gauge driver and check battery level */
            /* If battery < 5%, enter safe mode or shutdown */
            last_battery_check = current_time;
        }

        /* LED toggle for testing */
        if (current_time - last_led_toggle >= led_toggle_interval_ms) {
            led_toggle_for_test();
            last_led_toggle = current_time;
        }

        /* Calculate actual elapsed time */
        uint32_t elapsed = current_time - last_tick_time;

        /* Only tick if enough time has passed */
        if (elapsed >= tick_interval_ms) {
            app_tick_10ms();
            light_service_tick();
            last_tick_time = current_time;
        }

        /* Sleep for remaining time to maintain precision */
        uint32_t sleep_time = tick_interval_ms - (k_uptime_get_32() - last_tick_time);
        if (sleep_time > 0 && sleep_time < tick_interval_ms) {
            k_msleep(sleep_time);
        } else {
            k_yield();  /* Yield if no sleep needed */
        }
    }

    return 0;
}
