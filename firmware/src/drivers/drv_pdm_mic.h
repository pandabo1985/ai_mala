/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB PDM Microphone Driver Header
 *
 * Provides PDM microphone interface for audio capture.
 * Supports 8 kHz sampling rate, 16-bit mono PCM output.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize PDM microphone driver
 *
 * Configures PDM interface for 8 kHz, 16-bit mono audio capture.
 * Must be called before any other microphone functions.
 *
 * @return true if initialization successful, false otherwise
 */
bool mic_init(void);

/**
 * @brief Start PDM microphone capture
 *
 * Begins continuous audio capture using double-buffering.
 *
 * @return true if start successful, false otherwise
 */
bool mic_start(void);

/**
 * @brief Stop PDM microphone capture
 *
 * Stops audio capture and releases buffers.
 */
void mic_stop(void);

/**
 * @brief Check if new audio frame is available
 *
 * @return true if a new frame is ready to be read, false otherwise
 */
bool mic_has_frame(void);

/**
 * @brief Get audio frame data
 *
 * Retrieves pointer to the latest audio frame buffer.
 * The buffer remains valid until the next call to mic_get_frame().
 *
 * @param pcm Pointer to receive PCM data buffer pointer
 * @param samples Pointer to receive number of samples in frame
 * @return true if frame retrieved successfully, false otherwise
 */
bool mic_get_frame(int16_t **pcm, uint16_t *samples);
