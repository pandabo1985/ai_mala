/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB LED Strip Driver Header
 *
 * Provides RGB LED control using WS2812 LED strip (single-wire protocol).
 */

#pragma once

#include <stdint.h>

/**
 * @brief Initialize LED strip driver
 *
 * Configures WS2812 LED strip via SPI-based timing.
 * Must be called before any other LED functions.
 */
void led_init(void);

/**
 * @brief Set RGB LED color
 *
 * @param r Red component (0-255)
 * @param g Green component (0-255)
 * @param b Blue component (0-255)
 */
void led_set_rgb(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief Set LED brightness
 *
 * Scales the current RGB values by the brightness level.
 *
 * @param brightness Brightness level (0-255, where 255 is full brightness)
 */
void led_set_brightness(uint8_t brightness);

/**
 * @brief Turn off LED
 *
 * Sets all RGB channels to 0.
 */
void led_off(void);

/**
 * @brief Toggle LED for testing (multimeter)
 *
 * Toggles LED state every call for voltage measurement.
 */
void led_toggle_for_test(void);
