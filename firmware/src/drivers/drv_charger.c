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
#include <zephyr/devicetree.h>

/* Optional 4054 status GPIOs. 23AB_02 V2 does not assign these to MCU pins. */
#define BAT_FULL_NODE DT_NODELABEL(bat_full)
#define CHRG_NODE DT_NODELABEL(chrg)
#define PROG_NODE DT_NODELABEL(prog)

/* Charger status tracking */
static bool initialized = false;
static uint32_t charge_start_time = 0;

#if DT_NODE_EXISTS(BAT_FULL_NODE)
static const struct gpio_dt_spec bat_full_gpio = GPIO_DT_SPEC_GET(BAT_FULL_NODE, gpios);
#else
static const struct gpio_dt_spec bat_full_gpio = {0};
#endif

#if DT_NODE_EXISTS(CHRG_NODE)
static const struct gpio_dt_spec chrg_gpio = GPIO_DT_SPEC_GET(CHRG_NODE, gpios);
#else
static const struct gpio_dt_spec chrg_gpio = {0};
#endif

#if DT_NODE_EXISTS(PROG_NODE)
static const struct gpio_dt_spec prog_gpio = GPIO_DT_SPEC_GET(PROG_NODE, gpios);
#else
static const struct gpio_dt_spec prog_gpio = {0};
#endif

/* Initialize charger driver */
bool charger_init(void)
{
    /* Return success if already initialized (idempotent) */
    if (initialized) {
        return true;
    }

    log_info("[CHARGER] Initializing 4054 charger driver");

    int ret;

    if (!bat_full_gpio.port || !chrg_gpio.port) {
        log_info("[CHARGER] 4054 status pins are not connected in 23AB_02 V2");
        initialized = true;
        return true;
    }

    if (!device_is_ready(bat_full_gpio.port)) {
        log_error("[CHARGER] BAT_FULL GPIO device not ready");
        return false;
    }

    if (!device_is_ready(chrg_gpio.port)) {
        log_error("[CHARGER] CHRG GPIO device not ready");
        return false;
    }

    ret = gpio_pin_configure_dt(&bat_full_gpio, GPIO_INPUT);
    if (ret < 0) {
        log_error("[CHARGER] Failed to configure BAT_FULL pin: %d", ret);
        return false;
    }

    ret = gpio_pin_configure_dt(&chrg_gpio, GPIO_INPUT);
    if (ret < 0) {
        log_error("[CHARGER] Failed to configure CHRG pin: %d", ret);
        return false;
    }

    if (prog_gpio.port) {
        ret = gpio_pin_configure_dt(&prog_gpio, GPIO_INPUT);
        if (ret < 0) {
            log_warn("[CHARGER] Failed to configure PROG pin (optional): %d", ret);
        }
    }

    log_info("[CHARGER] GPIO pins configured successfully");
    log_info("[CHARGER] BAT_FULL: pin %u", bat_full_gpio.pin);
    log_info("[CHARGER] CHRG: pin %u", chrg_gpio.pin);
    if (prog_gpio.port) {
        log_info("[CHARGER] PROG: pin %u", prog_gpio.pin);
    }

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
