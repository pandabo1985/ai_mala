/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * BLE Control Service - LED and Device Control
 *
 * Provides control over LED effects and device commands via BLE.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief LED control command
 */
typedef struct {
    uint8_t red;            /**< Red value (0-255) */
    uint8_t green;          /**< Green value (0-255) */
    uint8_t blue;           /**< Blue value (0-255) */
    uint8_t brightness;     /**< Brightness (0-100) */
} led_control_t;

/**
 * @brief Device control command
 */
typedef enum {
    DEVICE_CMD_REBOOT = 0x01,
    DEVICE_CMD_FACTORY_RESET = 0x02,
    DEVICE_CMD_SLEEP = 0x03,
} device_cmd_t;

/**
 * @brief LED control callback
 *
 * Called when LED control command is received.
 *
 * @param control LED control structure
 */
typedef void (*led_control_callback_t)(const led_control_t *control);

/**
 * @brief Device command callback
 *
 * Called when device command is received.
 *
 * @param cmd Device command
 */
typedef void (*device_cmd_callback_t)(device_cmd_t cmd);

/**
 * @brief Initialize BLE control service
 *
 * @return true if initialization successful, false otherwise
 */
bool ble_control_service_init(void);

/**
 * @brief Register LED control callback
 *
 * @param callback Callback function
 */
void ble_control_register_led_callback(led_control_callback_t callback);

/**
 * @brief Register device command callback
 *
 * @param callback Callback function
 */
void ble_control_register_cmd_callback(device_cmd_callback_t callback);
