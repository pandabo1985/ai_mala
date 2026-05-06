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

/* GPIO pins for 4054 status - P0.10, P0.11, P0.12 */
#define BAT_FULL_PIN 10
#define CHRG_PIN 11
#define PROG_PIN 12

/* Charger status tracking */
static bool initialized = false;
static uint32_t charge_start_time = 0;

/* GPIO device and specs */
static const struct device *gpio_dev = NULL;
static struct gpio_dt_spec bat_full_gpio = {0};
static struct gpio_dt_spec chrg_gpio = {0};
static struct gpio_dt_spec prog_gpio = {0};

/* Initialize charger driver */
bool charger_init(void)
{
    /* Return success if already initialized (idempotent) */
    if (initialized) {
        return true;
    }

    log_info("[CHARGER] Initializing 4054 charger driver");

    /* Get GPIO device */
    gpio_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));
    if (!device_is_ready(gpio_dev)) {
        log_error("[CHARGER] GPIO0 device not ready");
        goto use_fake_mode;
    }

    /* Initialize GPIO specs */
    bat_full_gpio.port = gpio_dev;
    bat_full_gpio.pin = BAT_FULL_PIN;
    bat_full_gpio.dt_flags = GPIO_ACTIVE_LOW;

    chrg_gpio.port = gpio_dev;
    chrg_gpio.pin = CHRG_PIN;
    chrg_gpio.dt_flags = GPIO_ACTIVE_LOW;

    prog_gpio.port = gpio_dev;
    prog_gpio.pin = PROG_PIN;
    prog_gpio.dt_flags = GPIO_ACTIVE_LOW;

    /* Configure GPIO pins as inputs */
    int ret;

    ret = gpio_pin_configure_dt(&bat_full_gpio, GPIO_INPUT);
    if (ret < 0) {
        log_error("[CHARGER] Failed to configure BAT_FULL pin: %d", ret);
        goto use_fake_mode;
    }

    ret = gpio_pin_configure_dt(&chrg_gpio, GPIO_INPUT);
    if (ret < 0) {
        log_error("[CHARGER] Failed to configure CHRG pin: %d", ret);
        goto use_fake_mode;
    }

    ret = gpio_pin_configure_dt(&prog_gpio, GPIO_INPUT);
    if (ret < 0) {
        log_error("[CHARGER] Failed to configure PROG pin: %d", ret);
        goto use_fake_mode;
    }

    log_info("[CHARGER] GPIO pins configured successfully");
    log_info("[CHARGER] BAT_FULL: P0.%d", BAT_FULL_PIN);
    log_info("[CHARGER] CHRG: P0.%d", CHRG_PIN);
    log_info("[CHARGER] PROG: P0.%d", PROG_PIN);

    initialized = true;
    return true;

use_fake_mode:
    /* Fallback to fake mode if GPIO initialization failed */
    log_warn("[CHARGER] GPIO initialization failed");
    log_warn("[CHARGER] Using fake mode");
    gpio_dev = NULL;
    initialized = true;
    return true;
}

/* Get charging status */
charge_status_t charger_get_status(void)
{
    if (!initialized) {
        return CHARGE_STATUS_ERROR;
    }

    /* Fake mode if GPIO not configured */
    if (!gpio_dev || !bat_full_gpio.port || !chrg_gpio.port) {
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
