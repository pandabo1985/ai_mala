/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Wireless Charger Driver - NU1680 IC
 *
 * 23AB_02 V2 does not assign NU1680 control/status pins to the MCU.
 * This API reports safe default values unless a future board revision adds a
 * verified MCU control bus.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Wireless charging status
 */
typedef enum {
    WIRELESS_STATUS_NO_POWER = 0,    /**< No wireless power detected */
    WIRELESS_STATUS_CHARGING,        /**< Wireless charging active */
    WIRELESS_STATUS_FULL,            /**< Battery full */
    WIRELESS_STATUS_ERROR,           /**< Error condition */
    WIRELESS_STATUS_FOREIGN_OBJECT   /**< Foreign object detected */
} wireless_status_t;

/**
 * @brief Initialize wireless charger driver
 *
 * Records that NU1680 is present in the power path. No MCU control bus is
 * configured on 23AB_02 V2.
 *
 * @return true if initialization successful, false otherwise
 */
bool wireless_charger_init(void);

/**
 * @brief Get wireless charging status
 *
 * Returns a safe default on 23AB_02 V2 because status pins are not connected.
 *
 * @return Current wireless charging status
 */
wireless_status_t wireless_charger_get_status(void);

/**
 * @brief Check if wireless power is available
 *
 * @return true if wireless power detected, false otherwise
 */
bool wireless_charger_has_power(void);

/**
 * @brief Get received power in mW
 *
 * @return Received power in milliwatts
 */
uint16_t wireless_charger_get_power_mw(void);

/**
 * @brief Get coil temperature in Celsius
 *
 * @return Temperature in degrees Celsius
 */
int8_t wireless_charger_get_temperature(void);

/**
 * @brief Enable/disable wireless charging
 *
 * @param enable true to enable, false to disable
 * @return false on 23AB_02 V2 because EN/control is not assigned to MCU
 */
bool wireless_charger_enable(bool enable);

/**
 * @brief Dump all registers for debugging
 *
 * No-op on 23AB_02 V2 because no verified NU1680 register bus exists.
 */
void wireless_charger_dump_registers(void);
