/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Export Service Header
 *
 * Collects and exports RMS data, events, and audio summary for debugging.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize export service
 *
 * Must be called before using any other export service functions.
 */
void export_service_init(void);

/**
 * @brief Push RMS value to export buffer
 *
 * Stores RMS values periodically for later export.
 * Values are sampled/logged at a reduced rate to avoid flooding.
 *
 * @param rms RMS value to record
 */
void export_push_rms(float rms);

/**
 * @brief Mark a state transition or event
 *
 * Records key events like state transitions for debugging.
 *
 * @param event_name Name of the event (e.g., "idle", "recording", "export")
 */
void export_mark_event(const char *event_name);

/**
 * @brief Record audio recording summary
 *
 * Stores total bytes and duration of the audio recording.
 *
 * @param bytes Total bytes recorded
 * @param duration_ms Recording duration in milliseconds
 */
void export_audio_summary(uint32_t bytes, uint32_t duration_ms);

/**
 * @brief Flush all collected data to output
 *
 * Outputs all collected RMS values, events, and audio summary to logs.
 * Should be called in the APP_EXPORT state.
 */
void export_flush(void);

/**
 * @brief Check if export is complete
 *
 * @return true if export has finished, false otherwise
 */
bool export_done(void);

/**
 * @brief Update tick counter for timestamp tracking
 *
 * Should be called every 10ms to maintain accurate timestamps.
 *
 * @param tick Current tick counter value
 */
void export_tick(uint32_t tick);
