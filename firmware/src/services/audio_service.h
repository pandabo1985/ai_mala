/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Audio Service Header
 *
 * Manages audio recording with frame buffering and duration tracking.
 * Supports 8 kHz, 16-bit mono PCM with 50ms frames (400 samples).
 * Maximum recording duration: 10 seconds (200 frames).
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize audio service
 *
 * Initializes the PDM microphone driver and audio service state.
 * Must be called before any other audio service functions.
 *
 * @return true if initialization successful, false otherwise
 */
bool audio_service_init(void);

/**
 * @brief Start audio recording
 *
 * Begins audio capture. Recording will automatically stop after 10 seconds.
 *
 * @return true if recording started successfully, false otherwise
 */
bool audio_start_recording(void);

/**
 * @brief Stop audio recording
 *
 * Stops audio capture and resets recording state.
 */
void audio_stop_recording(void);

/**
 * @brief Check if new audio frame is available
 *
 * @return true if a new frame is ready to be consumed, false otherwise
 */
bool audio_has_new_frame(void);

/**
 * @brief Get audio frame data
 *
 * Retrieves pointer to the latest audio frame buffer.
 * The buffer remains valid until the next call to audio_get_frame().
 *
 * @param pcm Pointer to receive PCM data buffer pointer
 * @param samples Pointer to receive number of samples in frame
 * @return true if frame retrieved successfully, false otherwise
 */
bool audio_get_frame(int16_t **pcm, uint16_t *samples);

/**
 * @brief Check if currently recording
 *
 * @return true if recording is active, false otherwise
 */
bool audio_is_recording(void);

/**
 * @brief Get current recording duration
 *
 * @return Recording duration in milliseconds
 */
uint32_t audio_get_duration_ms(void);
