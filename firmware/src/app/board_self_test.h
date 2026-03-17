/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Board Self-Test
 *
 * Provides board bring-up validation and hardware verification.
 * Tests LED, IMU, and microphone initialization on boot.
 */

#pragma once

#include <stdbool.h>

/**
 * @brief Run board self-test
 *
 * Performs non-destructive hardware validation:
 * - LED PWM initialization
 * - IMU I2C communication and chip ID verification
 * - Microphone PDM initialization
 *
 * Logs test results for each component. Does not halt on failure
 * to allow debugging of partial hardware configurations.
 *
 * @return true if all tests pass, false if any test fails
 */
bool board_self_test_run(void);
