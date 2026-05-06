/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * BLE Status Service - Battery and Sensor Status
 *
 * Provides battery level, charging status, and sensor data via BLE.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Battery status structure
 */
typedef struct {
    uint8_t level;          /**< Battery level (0-100%) */
    uint16_t voltage_mv;    /**< Battery voltage in mV */
    bool charging;          /**< Charging status */
} battery_status_t;

/**
 * @brief IMU status structure
 */
typedef struct {
    float gyro_x;           /**< Gyroscope X (deg/s) */
    float gyro_y;           /**< Gyroscope Y (deg/s) */
    float gyro_z;           /**< Gyroscope Z (deg/s) */
    bool double_tap;        /**< Double tap detected */
} imu_status_t;

/**
 * @brief Initialize BLE status service
 *
 * @return true if initialization successful, false otherwise
 */
bool ble_status_service_init(void);

/**
 * @brief Update battery status
 *
 * Updates battery level and notifies connected clients.
 *
 * @param status Battery status structure
 * @return true if update successful, false otherwise
 */
bool ble_status_update_battery(const battery_status_t *status);

/**
 * @brief Update IMU status
 *
 * Updates IMU data and notifies connected clients.
 *
 * @param status IMU status structure
 * @return true if update successful, false otherwise
 */
bool ble_status_update_imu(const imu_status_t *status);

/**
 * @brief Get current battery status
 *
 * @param status Pointer to store battery status
 * @return true if status retrieved, false otherwise
 */
bool ble_status_get_battery(battery_status_t *status);
