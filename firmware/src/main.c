/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Firmware - Main Entry Point
 */

#include <zephyr/kernel.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/sys/time_units.h>
#include <zephyr/sys/util.h>
#include <hal/nrf_gpio.h>
#include <cmsis_core.h>
#include "board/board_config.h"
#include "drivers/drv_log.h"
#include "drivers/drv_led_strip.h"
#include "drivers/drv_fuel_gauge.h"
#include "drivers/drv_charger.h"
#include "drivers/drv_wireless_charger.h"
#include "drivers/drv_nfc.h"
#include "drivers/drv_bmi1720.h"
#include "drivers/drv_pdm_mic.h"
#include "app/board_self_test.h"
#include "app/app_state_machine.h"
#include "services/light_service.h"

/* BLE services - conditionally compiled based on nRF54L15 support */
#ifdef CONFIG_BLE_ENABLED
#include "services/ble_service.h"
#include "services/ble_status_service.h"
#include "services/ble_control_service.h"
#endif

/* Watchdog device */
static const struct device *wdt = NULL;
static int wdt_channel_id = -1;

static bool strict_boot_enabled(void)
{
    return IS_ENABLED(CONFIG_BRINGUP_STRICT_BOOT);
}

typedef struct {
    uint32_t pin;
    NRF_GPIO_Type *port;
    uint32_t mask;
} led_probe_target_t;

static led_probe_target_t led_probe_targets[] = {
    { .pin = NRF_GPIO_PIN_MAP(1, 12) },
    { .pin = NRF_GPIO_PIN_MAP(0, 4) },
    { .pin = NRF_GPIO_PIN_MAP(1, 11) },
};

static uint32_t led_probe_t0h_cycles;
static uint32_t led_probe_t0l_cycles;
static uint32_t led_probe_t1h_cycles;
static uint32_t led_probe_t1l_cycles;

static uint32_t led_probe_ns_to_cycles(uint32_t ns)
{
    uint64_t scaled = ((uint64_t)ns * SystemCoreClock) + 999999999ULL;
    uint32_t cycles = (uint32_t)(scaled / 1000000000ULL);

    return cycles == 0U ? 1U : cycles;
}

static void led_probe_dwt_init(void)
{
    /* Cortex-M33 DWT cycle counter runs at the CPU clock, giving ns-grade
     * resolution for WS2812 bit-bang. k_cycle_get_32() is only 1 MHz here and
     * cannot tell a 0-code from a 1-code. */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    led_probe_t0h_cycles = led_probe_ns_to_cycles(300U);
    led_probe_t0l_cycles = led_probe_ns_to_cycles(900U);
    led_probe_t1h_cycles = led_probe_ns_to_cycles(900U);
    led_probe_t1l_cycles = led_probe_ns_to_cycles(300U);
}

static void led_probe_wait_cycles(uint32_t cycles)
{
    uint32_t start = DWT->CYCCNT;

    while ((uint32_t)(DWT->CYCCNT - start) < cycles) {
    }
}

static void led_probe_send_bit(const led_probe_target_t *target, bool one)
{
    target->port->OUTSET = target->mask;
    led_probe_wait_cycles(one ? led_probe_t1h_cycles : led_probe_t0h_cycles);
    target->port->OUTCLR = target->mask;
    led_probe_wait_cycles(one ? led_probe_t1l_cycles : led_probe_t0l_cycles);
}

static void led_probe_send_byte(const led_probe_target_t *target, uint8_t value)
{
    for (int bit = 7; bit >= 0; bit--) {
        led_probe_send_bit(target, (value & BIT(bit)) != 0);
    }
}

static void led_probe_send_off(const led_probe_target_t *target)
{
    unsigned int key = irq_lock();

    /* All-zero GRB frame turns the WS2812 off. A warm reset (west flash) does
     * not cut LED power, so the chip keeps its latched colour until it receives
     * this new frame - we must actively send 0x000000, not just idle the pin. */
    led_probe_send_byte(target, 0);
    led_probe_send_byte(target, 0);
    led_probe_send_byte(target, 0);

    irq_unlock(key);
    k_busy_wait(300);
}

static void led_probe_init_targets(void)
{
    for (size_t i = 0; i < ARRAY_SIZE(led_probe_targets); i++) {
        uint32_t pin_number = led_probe_targets[i].pin;

        led_probe_targets[i].port = nrf_gpio_pin_port_decode(&pin_number);
        led_probe_targets[i].mask = BIT(pin_number);
        nrf_gpio_cfg(
            led_probe_targets[i].pin,
            NRF_GPIO_PIN_DIR_OUTPUT,
            NRF_GPIO_PIN_INPUT_DISCONNECT,
            NRF_GPIO_PIN_NOPULL,
            NRF_GPIO_PIN_H0H1,
            NRF_GPIO_PIN_NOSENSE);
        led_probe_targets[i].port->OUTCLR = led_probe_targets[i].mask;
    }
}

static void led_probe_run(void)
{
    led_probe_init_targets();
    led_probe_dwt_init();

    /* Send an all-zero (off) frame on every candidate DIN pin and repeat it
     * periodically. A warm reset (west flash) does not cut LED power, so the
     * WS2812 keeps its previously latched colour until it latches this frame. */
    while (1) {
        for (size_t i = 0; i < ARRAY_SIZE(led_probe_targets); i++) {
            led_probe_send_off(&led_probe_targets[i]);
        }
        k_msleep(500);
    }
}

#ifdef CONFIG_BLE_ENABLED
/* BLE LED control callback */
static void on_led_control(const led_control_t *control)
{
    log_info("[MAIN] LED control: R=%d G=%d B=%d Br=%d",
             control->red, control->green, control->blue, control->brightness);

    uint8_t brightness_pct = control->brightness > 100U ? 100U : control->brightness;
    uint8_t brightness = (uint8_t)(((uint16_t)brightness_pct * 255U) / 100U);

    led_set_rgb(control->red, control->green, control->blue);
    led_set_brightness(brightness);
}

/* BLE device command callback */
static void on_device_cmd(device_cmd_t cmd)
{
    log_info("[MAIN] Device command: 0x%02X", cmd);

    switch (cmd) {
        case DEVICE_CMD_REBOOT:
            log_info("[MAIN] Rebooting device...");
            k_msleep(100);
            sys_reboot(SYS_REBOOT_COLD);
            break;
        case DEVICE_CMD_FACTORY_RESET:
            log_info("[MAIN] Factory reset not implemented");
            break;
        case DEVICE_CMD_SLEEP:
            log_info("[MAIN] Sleep mode not implemented");
            break;
        default:
            log_warn("[MAIN] Unknown device command: 0x%02X", cmd);
            break;
    }
}
#endif /* CONFIG_BLE_ENABLED */

/* Safe mode: blink red LED */
static void enter_safe_mode(void)
{
    log_error("[BOOT] Entering safe mode");
    led_init();

    /* Blink red LED to indicate error */
    while (1) {
        led_set_rgb(255, 0, 0);
        led_set_brightness(32);
        k_msleep(500);
        led_off();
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

    led_probe_run();

    /* Initialize watchdog */
    if (!init_watchdog()) {
        log_error("[BOOT] Watchdog init failed");
        /* Continue without watchdog */
    }

    /* Run board self-test */
    bool test_passed = board_self_test_run();
    if (!test_passed) {
        log_error("[BOOT] Self-test reported bring-up issues");
        if (strict_boot_enabled()) {
            log_error("[BOOT] Strict boot enabled, entering safe mode");
            enter_safe_mode();
            return 1;
        }
        log_warn("[BOOT] Self-test failed, continuing for bring-up");
    }

#ifdef CONFIG_BLE_ENABLED
    /* Initialize BLE services */
    log_info("[BOOT] Initializing BLE services");
    if (!ble_service_init()) {
        log_error("[BOOT] BLE service init failed");
    }
    if (!ble_status_service_init()) {
        log_error("[BOOT] BLE status service init failed");
    }
    if (!ble_control_service_init()) {
        log_error("[BOOT] BLE control service init failed");
    }

    /* Register BLE callbacks */
    ble_control_register_led_callback(on_led_control);
    ble_control_register_cmd_callback(on_device_cmd);
#endif /* CONFIG_BLE_ENABLED */

    /* Initialize fuel gauge */
    if (!fuel_gauge_init()) {
        log_error("[BOOT] Fuel gauge init failed");
    }

    /* Initialize charger */
    if (!charger_init()) {
        log_error("[BOOT] Charger init failed");
    }

    /* Initialize wireless charger */
    if (!wireless_charger_init()) {
        log_error("[BOOT] Wireless charger init failed");
    }

    /* Initialize LED driver */
    led_init();
    light_service_init();
    light_set_mode(LIGHT_RMS_RESONANCE);
    light_update_resonance(80);

    /* Initialize NFC */
    if (!nfc_init()) {
        log_error("[BOOT] NFC init failed");
    } else {
        /* Set device info for NFC */
        nfc_set_device_info("ARCH_BEAD", "1.0.0");
        nfc_enable(true);
    }

    /* Initialize BMI1720 IMU */
    if (!imu_init()) {
        log_error("[BOOT] BMI1720 init failed");
    } else {
        uint8_t chip_id = 0;
        if (imu_read_chip_id(&chip_id)) {
            log_info("[BOOT] BMI1720 chip ID: 0x%02X", chip_id);
        }
    }

    /* Initialize PDM microphone */
    if (!mic_init()) {
        log_error("[BOOT] PDM microphone init failed");
    }

    /* Initialize application */
    bool app_ready = app_init();
    if (!app_ready) {
        log_error("[BOOT] App init failed");
        if (strict_boot_enabled()) {
            log_error("[BOOT] Strict boot enabled, rebooting...");
            k_msleep(1000);
            sys_reboot(SYS_REBOOT_COLD);
        }
        log_warn("[BOOT] App init failed, continuing for bring-up without app state machine");
    }

    /* Main loop */
    uint32_t last_tick_time = k_uptime_get_32();
    uint32_t last_battery_check = 0;
    const uint32_t tick_interval_ms = 10;
    const uint32_t battery_check_interval_ms = 60000;  /* Check every 60s */

    while (1) {
        /* Feed watchdog */
        if (wdt != NULL && wdt_channel_id >= 0) {
            wdt_feed(wdt, wdt_channel_id);
        }

        uint32_t current_time = k_uptime_get_32();

        /* Periodic battery check and BLE update */
        if (current_time - last_battery_check >= battery_check_interval_ms) {
            uint8_t soc = fuel_gauge_get_soc();
            uint16_t voltage = fuel_gauge_get_voltage_mv();
            bool charging = fuel_gauge_is_charging();

            /* Check charger status */
            charge_status_t charge_status = charger_get_status();
            const char *charge_str[] = {
                "not charging", "charging", "full", "error"
            };

            /* Check wireless charger */
            bool wireless_power = wireless_charger_has_power();

            log_info("[MAIN] Battery: %d%%, %dmV, %s",
                     soc, voltage, charging ? "charging" : "not charging");
            log_info("[MAIN] Charger: %s, Wireless: %s",
                     charge_str[charge_status],
                     wireless_power ? "active" : "inactive");

            if (wireless_power) {
                uint16_t power_mw = wireless_charger_get_power_mw();
                int8_t temp = wireless_charger_get_temperature();
                log_info("[MAIN] Wireless: %dmW, %d°C", power_mw, temp);
            }

#ifdef CONFIG_BLE_ENABLED
            /* Update BLE status */
            battery_status_t battery_status = {
                .level = soc,
                .voltage_mv = voltage,
                .charging = charging
            };
            ble_status_update_battery(&battery_status);
#endif /* CONFIG_BLE_ENABLED */

            /* Low battery protection */
            if (soc < 5 && !charging) {
                log_warn("[MAIN] Low battery, entering safe mode");
                enter_safe_mode();
            }

            last_battery_check = current_time;
        }

        /* Calculate actual elapsed time */
        uint32_t elapsed = current_time - last_tick_time;

        /* Only tick if enough time has passed */
        if (elapsed >= tick_interval_ms) {
            if (app_ready) {
                app_tick_10ms();
            }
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
