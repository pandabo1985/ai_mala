/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB LED Strip Driver Header
 *
 * Drives the U8 single-wire DIN interface. The exact LED BOM is still open in
 * 23AB_02 V2, so the default frame timing targets WS2812/SK6812-compatible
 * 800 kHz RGB LEDs and the DIN pin remains devicetree-configurable.
 */

#pragma once

#include <stdint.h>

/**
 * @brief Initialize LED strip driver
 *
 * Configures the devicetree-selected single-wire DIN GPIO.
 */
void led_init(void);

/**
 * @brief Set RGB LED color
 *
 * Sends an RGB frame over the single-wire LED protocol.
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
