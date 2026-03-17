/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB RMS Service Header
 *
 * Provides RMS computation and brightness mapping for audio input.
 */

#pragma once

#include <stdint.h>

/**
 * @brief Compute RMS value from PCM samples
 *
 * Calculates the Root Mean Square of the provided PCM samples.
 *
 * @param pcm Pointer to PCM sample buffer
 * @param samples Number of samples in the buffer
 * @return RMS value as float
 */
float rms_compute(int16_t *pcm, uint16_t samples);

/**
 * @brief Apply lowpass filter to RMS value
 *
 * Smooths RMS values over time using a first-order lowpass filter.
 *
 * @param rms Current RMS value
 * @return Filtered RMS value
 */
float rms_lowpass(float rms);

/**
 * @brief Convert RMS value to LED brightness
 *
 * Maps RMS value to brightness level (0-255) with appropriate scaling.
 *
 * @param rms RMS value to convert
 * @return Brightness level (0-255)
 */
uint8_t rms_to_brightness(float rms);

/**
 * @brief Reset RMS service state
 *
 * Resets the lowpass filter state to zero. Should be called at the
 * start of each new recording to prevent carryover from previous recordings.
 */
void rms_service_reset(void);
