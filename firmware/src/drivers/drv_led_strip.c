/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB LED Driver Implementation (Test version)
 *
 * Simple GPIO control for LED testing with multimeter.
 * LED will toggle every 1 second.
 */

#include "drv_led_strip.h"
#include "drv_log.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/device.h>

/* LED GPIO pin - A3 = P1.12 */
#define LED_PORT "GPIO_1"
#define LED_PIN 12

static const struct device *gpio_dev;
static bool led_state = false;
static bool initialized = false;

void led_init(void)
{
    /* Return if already initialized (idempotent) */
    if (initialized) {
        return;
    }

    gpio_dev = device_get_binding(LED_PORT);

    if (!gpio_dev) {
        log_error("[LED] Failed to get GPIO device");
        return;
    }

    /* Configure as output, initially low */
    int ret = gpio_pin_configure(gpio_dev, LED_PIN, GPIO_OUTPUT_INACTIVE);

    if (ret < 0) {
        log_error("[LED] Failed to configure LED pin: %d", ret);
        return;
    }

    initialized = true;
    log_info("[LED] LED driver initialized on P1.12 (A3)");
    log_info("[LED] LED will blink every 1 second for testing");
}

void led_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    if (!initialized) {
        return;
    }

    /* Turn on LED if any color is non-zero */
    bool should_be_on = (r > 0 || g > 0 || b > 0);

    if (should_be_on != led_state) {
        gpio_pin_set(gpio_dev, LED_PIN, should_be_on ? 1 : 0);
        led_state = should_be_on;
        log_info("[LED] LED %s - Voltage: %s",
                 should_be_on ? "ON" : "OFF",
                 should_be_on ? "3.3V" : "0V");
    }
}

void led_set_brightness(uint8_t brightness)
{
    if (!initialized) {
        return;
    }

    bool should_be_on = (brightness > 128);

    if (should_be_on != led_state) {
        gpio_pin_set(gpio_dev, LED_PIN, should_be_on ? 1 : 0);
        led_state = should_be_on;
        log_info("[LED] LED %s - Voltage: %s",
                 should_be_on ? "ON" : "OFF",
                 should_be_on ? "3.3V" : "0V");
    }
}

void led_off(void)
{
    if (!initialized) {
        return;
    }

    if (led_state) {
        gpio_pin_set(gpio_dev, LED_PIN, 0);
        led_state = false;
        log_info("[LED] LED OFF - Voltage: 0V");
    }
}

/* Test function - toggle LED state */
void led_toggle_for_test(void)
{
    if (!initialized) {
        return;
    }

    led_state = !led_state;
    gpio_pin_set(gpio_dev, LED_PIN, led_state ? 1 : 0);
    log_info("[LED] TEST: LED %s - Measure voltage on A3 pin: %s",
             led_state ? "ON" : "OFF",
             led_state ? "3.3V" : "0V");
}
