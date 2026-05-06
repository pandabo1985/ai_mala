/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Charger Driver - 4054 Charging IC
 *
 * Provides interface to 4054 charging management IC via GPIO status pins.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Charging status
 */
typedef enum {
    CHARGE_STATUS_NOT_CHARGING = 0,  /**< Not charging */
    CHARGE_STATUS_CHARGING,          /**< Charging in progress */
    CHARGE_STATUS_FULL,              /**< Battery full */
    CHARGE_STATUS_ERROR              /**< Charging error */
} charge_status_t;

/**
 * @brief Initialize charger driver
 *
 * Configures GPIO pins for reading 4054 status signals.
 *
 * @return true if initialization successful, false otherwise
 */
bool charger_init(void);

/**
 * @brief Get charging status
 *
 * Reads GPIO pins to determine current charging status.
 *
 * @return Current charging status
 */
charge_status_t charger_get_status(void);

/**
 * @brief Check if battery is full
 *
 * @return true if battery is full, false otherwise
 */
bool charger_is_full(void);

/**
 * @brief Check if charging is in progress
 *
 * @return true if charging, false otherwise
 */
bool charger_is_charging(void);

/**
 * @brief Get charging progress (0-100%)
 *
 * Estimates charging progress based on status and time.
 * Note: This is an estimate, not precise measurement.
 *
 * @return Charging progress percentage (0-100)
 */
uint8_t charger_get_progress(void);
