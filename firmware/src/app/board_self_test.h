/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Board Self-Test
 *
 * Provides board bring-up validation and hardware verification.
 * Probes non-LP6248 modules on boot without permanently changing hardware
 * state. LP6248 remains a non-fatal probe until its register map is verified.
 */

#pragma once

#include <stdbool.h>

/**
 * @brief Run board self-test
 *
 * Performs non-destructive hardware validation:
 * - Single-wire LED initialization request
 * - BMI1720 I2C communication and chip ID read
 * - Microphone PDM initialization
 * - NFC Type 2 Tag setup
 * - 4054 and NU1680 driver readiness/fallback state
 *
 * Logs test results for each component. Boot failure policy is controlled by
 * CONFIG_BRINGUP_STRICT_BOOT in main.c so bring-up can continue when useful.
 *
 * @return true if all tests pass, false if any test fails
 */
bool board_self_test_run(void);
