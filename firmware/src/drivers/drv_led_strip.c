/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB LED Strip Driver Implementation
 *
 * Controls WS2812 LED strip using Zephyr LED Strip API.
 * Maintains compatibility with existing light_service interface.
 */

#include "drv_led_strip.h"
#include "drv_log.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <string.h>

/* Number of LEDs in the strip */
#define NUM_LEDS 3

/* Current RGB state (0-255 range) */
static uint8_t current_r = 0;
static uint8_t current_g = 0;
static uint8_t current_b = 0;
static uint8_t current_brightness = 255;

/* LED strip device */
static const struct device *led_strip_dev;
static struct led_rgb pixels[NUM_LEDS];

/**
 * @brief Apply brightness scaling to color value
 */
static uint8_t apply_brightness(uint8_t color, uint8_t brightness)
{
    return (uint8_t)(((uint32_t)color * brightness) / 255);
}

/**
 * @brief Update physical LED strip with current pixel values
 */
static void update_strip(void)
{
    if (led_strip_dev && device_is_ready(led_strip_dev)) {
        led_strip_update_rgb(led_strip_dev, pixels, NUM_LEDS);
    }
}

void led_init(void)
{
    led_strip_dev = DEVICE_DT_GET(DT_ALIAS(led_strip));

    if (!device_is_ready(led_strip_dev)) {
        log_error("[LED] Strip device not ready - check devicetree");
        return;
    }

    /* Initialize all pixels to off */
    memset(pixels, 0, sizeof(pixels));
    update_strip();

    log_info("[LED] Strip init ok");
}

void led_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    current_r = r;
    current_g = g;
    current_b = b;

    /* Apply brightness and update all LEDs with same color */
    uint8_t scaled_r = apply_brightness(r, current_brightness);
    uint8_t scaled_g = apply_brightness(g, current_brightness);
    uint8_t scaled_b = apply_brightness(b, current_brightness);

    for (int i = 0; i < NUM_LEDS; i++) {
        pixels[i].r = scaled_r;
        pixels[i].g = scaled_g;
        pixels[i].b = scaled_b;
    }

    update_strip();
}

void led_set_brightness(uint8_t brightness)
{
    current_brightness = brightness;
    /* Re-apply current RGB with new brightness */
    led_set_rgb(current_r, current_g, current_b);
}

void led_off(void)
{
    current_r = 0;
    current_g = 0;
    current_b = 0;

    memset(pixels, 0, sizeof(pixels));
    update_strip();
}
