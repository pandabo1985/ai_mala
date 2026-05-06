/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Charger Driver - 4054 Charging IC
 */

#include "drv_charger.h"
#include "drv_log.h"
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>

/* GPIO pins for 4054 status
 * Note: These are placeholders. Update with actual pin assignments from hardware team.
 * Current pins: P0.10 (BAT_FULL), P0.11 (CHRG), P0.12 (PROG)
 */

/* Charger status tracking */
static bool initialized = false;
static uint32_t charge_start_time = 0;

/* GPIO specs - will be initialized at runtime if available */
static struct gpio_dt_spec bat_full_gpio = {0};
static struct gpio_dt_spec chrg_gpio = {0};
static struct gpio_dt_spec prog_gpio = {0};

/* Initialize charger driver */
bool charger_init(void)
{
    log_info("[CHARGER] Initializing 4054 charger driver");

    /* For now, use fake mode since GPIO pins are not yet configured in device tree
     * TODO: Configure GPIO pins in device tree and initialize them here
     */
    log_warn("[CHARGER] GPIO pins not configured in device tree");
    log_warn("[CHARGER] Using fake mode");
    initialized = true;
    return true;

    /* Future implementation when GPIO is configured:
     *
     * const struct device *gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));
     * if (!device_is_ready(gpio0)) {
     *     log_error("[CHARGER] GPIO0 device not ready");
     *     return false;
     * }
     *
     * bat_full_gpio.port = gpio0;
     * bat_full_gpio.pin = 10;
     * bat_full_gpio.dt_flags = GPIO_ACTIVE_LOW;
     *
     * chrg_gpio.port = gpio0;
     * chrg_gpio.pin = 11;
     * chrg_gpio.dt_flags = GPIO_ACTIVE_LOW;
     *
     * prog_gpio.port = gpio0;
     * prog_gpio.pin = 12;
     * prog_gpio.dt_flags = GPIO_ACTIVE_LOW;
     *
     * gpio_pin_configure_dt(&bat_full_gpio, GPIO_INPUT);
     * gpio_pin_configure_dt(&chrg_gpio, GPIO_INPUT);
     * gpio_pin_configure_dt(&prog_gpio, GPIO_INPUT);
     */
}

/* Get charging status */
charge_status_t charger_get_status(void)
{
    if (!initialized) {
        return CHARGE_STATUS_ERROR;
    }

    /* Fake mode if GPIO not configured */
    if (!bat_full_gpio.port || !chrg_gpio.port) {
        return CHARGE_STATUS_NOT_CHARGING;
    }

    /* Read GPIO pins
     * 4054 IC status:
     * - BAT_FULL: LOW when full, HIGH otherwise
     * - CHRG: LOW when charging, HIGH otherwise
     */
    int bat_full = gpio_pin_get_dt(&bat_full_gpio);
    int chrg = gpio_pin_get_dt(&chrg_gpio);

    if (bat_full < 0 || chrg < 0) {
        log_error("[CHARGER] Failed to read GPIO pins");
        return CHARGE_STATUS_ERROR;
    }

    /* Determine status */
    if (bat_full == 0) {
        /* BAT_FULL is LOW - battery full */
        return CHARGE_STATUS_FULL;
    } else if (chrg == 0) {
        /* CHRG is LOW - charging in progress */
        if (charge_start_time == 0) {
            charge_start_time = k_uptime_get_32();
        }
        return CHARGE_STATUS_CHARGING;
    } else {
        /* Both HIGH - not charging */
        charge_start_time = 0;
        return CHARGE_STATUS_NOT_CHARGING;
    }
}

/* Check if battery is full */
bool charger_is_full(void)
{
    return charger_get_status() == CHARGE_STATUS_FULL;
}

/* Check if charging */
bool charger_is_charging(void)
{
    charge_status_t status = charger_get_status();
    return status == CHARGE_STATUS_CHARGING;
}

/* Get charging progress */
uint8_t charger_get_progress(void)
{
    charge_status_t status = charger_get_status();

    if (status == CHARGE_STATUS_FULL) {
        return 100;
    }

    if (status != CHARGE_STATUS_CHARGING || charge_start_time == 0) {
        return 0;
    }

    /* Estimate progress based on time
     * Assume 1.5 hour (90 minutes) for full charge
     */
    uint32_t elapsed_ms = k_uptime_get_32() - charge_start_time;
    uint32_t elapsed_min = elapsed_ms / 60000;

    if (elapsed_min >= 90) {
        return 99;  /* Almost full */
    }

    return (uint8_t)((elapsed_min * 100) / 90);
}
