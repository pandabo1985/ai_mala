/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB App State Machine Header
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Application state enumeration
 */
typedef enum {
    APP_IDLE,              /**< Idle state, waiting for double tap */
    APP_CONFIRM_WINDOW,    /**< Confirmation window, waiting for rotation */
    APP_RECORDING,         /**< Recording audio with RMS feedback */
    APP_FINISHING,         /**< Finishing recording, fading out */
    APP_EXPORT,            /**< Exporting recorded data */
} app_state_t;

/**
 * @brief Initialize application state machine
 *
 * @return true if initialization successful, false otherwise
 */
bool app_init(void);

/**
 * @brief 10ms tick function for app state machine
 *
 * Should be called every 10ms from the main loop.
 */
void app_tick_10ms(void);

/**
 * @brief Get current application state
 *
 * @return Current application state
 */
app_state_t app_get_state(void);
