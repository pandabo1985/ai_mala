/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB LED Strip Driver Header
 *
 * Hardware Design (from 23AB_02_电路原理图技术指导.md):
 * - LED Driver Chip: U8 (LED driver IC)
 * - Interface: DOUT, DIN (LED strip protocol)
 * - Power: +BAT (battery voltage)
 *
 * Current Implementation: SIMPLIFIED TEST VERSION
 * - Single GPIO control (P1.12/A3)
 * - Basic on/off functionality
 * - Compliance: 40% with hardware design
 *
 * Production TODO: Implement U8 chip driver with DOUT/DIN control
 */

#pragma once

#include <stdint.h>

/**
 * @brief Initialize LED strip driver
 *
 * Current: Configures GPIO P1.12 for basic on/off control
 * Production: Should initialize U8 LED driver chip via DOUT/DIN
 */
void led_init(void);

/**
 * @brief Set RGB LED color
 *
 * Current: Simple on/off based on any non-zero value
 * Production: Should send RGB data to U8 chip via LED strip protocol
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
