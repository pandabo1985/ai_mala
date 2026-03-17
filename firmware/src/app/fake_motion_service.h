/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Fake Motion Service for Unit Testing
 *
 * This is a test double for the motion service, used only in unit tests.
 */

#pragma once

#include <stdbool.h>

/**
 * @brief Set fake double tap state
 *
 * @param detected true if double tap should be detected
 */
void fake_motion_set_double_tap(bool detected);

/**
 * @brief Get fake double tap state
 *
 * @return true if double tap is detected
 */
bool fake_motion_get_double_tap(void);

/**
 * @brief Set fake delta angle
 *
 * @param angle_deg Delta angle in degrees
 */
void fake_motion_set_delta_angle(float angle_deg);

/**
 * @brief Get fake delta angle
 *
 * @return Delta angle in degrees
 */
float fake_motion_get_delta_angle(void);

/**
 * @brief Reset fake motion service state
 */
void fake_motion_reset(void);
