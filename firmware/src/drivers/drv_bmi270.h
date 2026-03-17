/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB BMI270 IMU Driver Header
 *
 * Provides interface to BMI270 6-axis IMU for gyroscope and tap detection.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize BMI270 IMU
 *
 * Configures I2C communication and initializes the BMI270 sensor.
 * Must be called before any other IMU functions.
 *
 * @return true if initialization successful, false otherwise
 */
bool imu_init(void);

/**
 * @brief Read BMI270 chip ID
 *
 * Reads the chip ID register to verify communication with the sensor.
 * Expected chip ID for BMI270 is 0x24.
 *
 * @param chip_id Pointer to store the chip ID value
 * @return true if read successful, false otherwise
 */
bool imu_read_chip_id(uint8_t *chip_id);

/**
 * @brief Read gyroscope data
 *
 * Reads the current gyroscope angular velocity in degrees per second.
 *
 * @param gx Pointer to store X-axis gyro value (deg/s)
 * @param gy Pointer to store Y-axis gyro value (deg/s)
 * @param gz Pointer to store Z-axis gyro value (deg/s)
 * @return true if read successful, false otherwise
 */
bool imu_read_gyro(float *gx, float *gy, float *gz);

/**
 * @brief Check for double tap event
 *
 * Checks if a double tap has been detected by the BMI270's hardware
 * tap detection feature. This function clears the tap flag after reading.
 *
 * @return true if double tap detected, false otherwise
 */
bool imu_is_double_tap(void);
