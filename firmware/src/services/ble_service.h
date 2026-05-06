/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * BLE Service - Core Bluetooth Management
 *
 * Manages BLE stack initialization, advertising, and connection lifecycle.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief BLE connection state
 */
typedef enum {
    BLE_STATE_DISCONNECTED = 0,
    BLE_STATE_ADVERTISING,
    BLE_STATE_CONNECTED,
    BLE_STATE_ERROR
} ble_state_t;

/**
 * @brief BLE connection callback
 *
 * Called when connection state changes.
 *
 * @param state New connection state
 */
typedef void (*ble_state_callback_t)(ble_state_t state);

/**
 * @brief Initialize BLE service
 *
 * Initializes the Bluetooth stack and starts advertising.
 *
 * @return true if initialization successful, false otherwise
 */
bool ble_service_init(void);

/**
 * @brief Start BLE advertising
 *
 * Starts advertising with device name and services.
 *
 * @return true if advertising started, false otherwise
 */
bool ble_service_start_advertising(void);

/**
 * @brief Stop BLE advertising
 *
 * Stops advertising.
 *
 * @return true if advertising stopped, false otherwise
 */
bool ble_service_stop_advertising(void);

/**
 * @brief Get current BLE state
 *
 * @return Current BLE connection state
 */
ble_state_t ble_service_get_state(void);

/**
 * @brief Check if BLE is connected
 *
 * @return true if connected, false otherwise
 */
bool ble_service_is_connected(void);

/**
 * @brief Register state change callback
 *
 * @param callback Callback function to call on state change
 */
void ble_service_register_callback(ble_state_callback_t callback);

/**
 * @brief Disconnect current connection
 *
 * @return true if disconnect initiated, false otherwise
 */
bool ble_service_disconnect(void);
