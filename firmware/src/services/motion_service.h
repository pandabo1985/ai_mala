/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Motion Service Header
 *
 * Manages motion detection including rotation angle integration and
 * reverse rotation detection using BMI1720 gyroscope data.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize motion service
 *
 * Initializes the BMI1720 IMU and motion tracking state.
 * Must be called before any other motion service functions.
 *
 * @return true if initialization successful, false otherwise
 */
bool motion_service_init(void);

/**
 * @brief Update motion state
 *
 * Should be called periodically (every 10ms) to update motion tracking.
 * Reads gyroscope data and integrates rotation angle.
 */
void motion_service_update(void);

/**
 * @brief Get integrated rotation angle
 *
 * Returns the accumulated rotation angle around the Z-axis (vertical)
 * since the last reset.
 *
 * @return Rotation angle in degrees
 */
float motion_get_delta_angle_deg(void);

/**
 * @brief Check for reverse rotation
 *
 * Detects if the rotation direction has reversed (e.g., from clockwise
 * to counter-clockwise or vice versa).
 *
 * @return true if reverse rotation detected, false otherwise
 */
bool motion_has_reverse_rotation(void);

/**
 * @brief Check for double tap
 *
 * Checks if a double tap has been detected by the IMU.
 *
 * @return true if double tap detected, false otherwise
 */
bool motion_get_double_tap(void);

/**
 * @brief Reset angle accumulator
 *
 * Resets the integrated rotation angle to zero and clears the
 * reverse rotation flag.
 */
void motion_reset_angle(void);
