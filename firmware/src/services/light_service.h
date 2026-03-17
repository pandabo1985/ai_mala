/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Light Service Header
 *
 * Manages LED lighting modes and effects for the 23AB device.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Light mode enumeration
 */
typedef enum {
    LIGHT_OFF,              /**< LED off */
    LIGHT_BREATH,           /**< Breathing effect (sine wave) */
    LIGHT_FLASH_WHITE,      /**< Timed white flash */
    LIGHT_RMS_RESONANCE,    /**< Brightness controlled by RMS input */
    LIGHT_FINISH_FADE,      /**< Fade out effect */
} light_mode_t;

/**
 * @brief Initialize light service
 *
 * Must be called before using any other light service functions.
 */
void light_service_init(void);

/**
 * @brief Tick function for light service
 *
 * Should be called every 10ms from the main loop to update light effects.
 */
void light_service_tick(void);

/**
 * @brief Set light mode
 *
 * @param mode Desired light mode
 */
void light_set_mode(light_mode_t mode);

/**
 * @brief Get current light mode
 *
 * @return Current light mode
 */
light_mode_t light_service_get_mode(void);

/**
 * @brief Update resonance mode brightness
 *
 * Updates the LED brightness in LIGHT_RMS_RESONANCE mode based on RMS input.
 *
 * @param brightness Brightness level (0-255)
 */
void light_update_resonance(uint8_t brightness);

/**
 * @brief Trigger white flash
 *
 * Flashes the LED white for the specified duration.
 *
 * @param duration_ms Flash duration in milliseconds
 */
void light_flash_white(uint32_t duration_ms);

/**
 * @brief Trigger finish and fade out
 *
 * Initiates the fade out effect.
 */
void light_finish_and_fadeout(void);

/**
 * @brief Check if finish fade is complete
 *
 * @return true if fade out is complete, false otherwise
 */
bool light_finish_done(void);
