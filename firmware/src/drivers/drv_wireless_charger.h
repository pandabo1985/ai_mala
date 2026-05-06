/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Wireless Charger Driver - NU1680 IC
 *
 * Provides interface to NU1680 wireless charging receiver IC via I2C.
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
 * Configures I2C communication with NU1680 IC.
 *
 * @return true if initialization successful, false otherwise
 */
bool wireless_charger_init(void);

/**
 * @brief Get wireless charging status
 *
 * Reads status from NU1680 IC via I2C.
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
 * @return true if successful, false otherwise
 */
bool wireless_charger_enable(bool enable);

/**
 * @brief Dump all registers for debugging
 *
 * Useful for hardware debugging and verifying register addresses.
 * Prints all register values from 0x00 to 0x10.
 */
void wireless_charger_dump_registers(void);
