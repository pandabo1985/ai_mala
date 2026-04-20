/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB BMI1720 IMU Driver Header
 *
 * Provides interface to BMI1720 6-axis IMU for gyroscope and tap detection.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize BMI1720 IMU
 *
 * Configures I2C communication and initializes the BMI1720 sensor.
 * Must be called before any other IMU functions.
 *
 * @return true if initialization successful, false otherwise
 */
bool imu_init(void);

/**
 * @brief Read BMI1720 chip ID
 *
 * Reads the chip ID register to verify communication with the sensor.
 * Expected chip ID for BMI1720 is 0x1B.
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
 * Checks if a double tap has been detected by the BMI1720's hardware
 * tap detection feature. This function clears the tap flag after reading.
 *
 * @return true if double tap detected, false otherwise
 */
bool imu_is_double_tap(void);

#ifdef CONFIG_BMI1720_FAKE
/**
 * @brief Set fake gyroscope values (test mode only)
 *
 * @param gx X-axis gyro value (deg/s)
 * @param gy Y-axis gyro value (deg/s)
 * @param gz Z-axis gyro value (deg/s)
 */
void fake_imu_set_gyro(float gx, float gy, float gz);

/**
 * @brief Set fake Z-axis gyroscope value (test mode only)
 *
 * @param gz Z-axis gyro value (deg/s)
 */
void fake_imu_set_gyro_z(float gz);

/**
 * @brief Set fake double tap event (test mode only)
 *
 * @param tap true to trigger double tap, false to clear
 */
void fake_imu_set_double_tap(bool tap);

/**
 * @brief Reset fake IMU state (test mode only)
 */
void fake_imu_reset(void);
#endif
