/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Audio Service Implementation
 *
 * Manages audio recording with automatic 10-second timeout.
 */

#include "audio_service.h"
#include "../drivers/drv_pdm_mic.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(audio_service, LOG_LEVEL_INF);

/* Audio configuration */
#define AUDIO_SAMPLE_RATE_HZ        8000
#define AUDIO_SAMPLES_PER_FRAME     400     /* 50ms at 8kHz */
#define AUDIO_FRAME_DURATION_MS     50
#define AUDIO_MAX_DURATION_MS       10000   /* 10 seconds */
#define AUDIO_MAX_FRAMES            (AUDIO_MAX_DURATION_MS / AUDIO_FRAME_DURATION_MS)

/* Service state */
static struct {
    bool initialized;
    bool recording;
    uint32_t frame_count;
    uint32_t duration_ms;
    bool new_frame_available;
    int16_t *current_frame;
    uint16_t current_samples;
} audio_state = {0};

/* Mutex for protecting audio_state */
static K_MUTEX_DEFINE(audio_mutex);

/* Work queue for processing audio frames */
static void audio_work_handler(struct k_work *work);
K_WORK_DEFINE(audio_work, audio_work_handler);

/* Timer for checking microphone frames */
static void audio_timer_handler(struct k_timer *timer);
K_TIMER_DEFINE(audio_timer, audio_timer_handler, NULL);

static void audio_work_handler(struct k_work *work)
{
    ARG_UNUSED(work);

    k_mutex_lock(&audio_mutex, K_FOREVER);

    if (!audio_state.recording) {
        k_mutex_unlock(&audio_mutex);
        return;
    }

    k_mutex_unlock(&audio_mutex);

    /* Check if microphone has a new frame */
    if (mic_has_frame()) {
        int16_t *pcm = NULL;
        uint16_t samples = 0;

        if (mic_get_frame(&pcm, &samples)) {
            k_mutex_lock(&audio_mutex, K_FOREVER);

            /* Store frame reference */
            audio_state.current_frame = pcm;
            audio_state.current_samples = samples;
            audio_state.new_frame_available = true;

            /* Update duration and frame count */
            audio_state.frame_count++;
            audio_state.duration_ms = audio_state.frame_count * AUDIO_FRAME_DURATION_MS;

            k_mutex_unlock(&audio_mutex);

            /* Note: State machine controls recording lifecycle */
            /* Do not auto-stop here to avoid race conditions */
        }
    }
}

static void audio_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);
    k_work_submit(&audio_work);
}

bool audio_service_init(void)
{
    if (audio_state.initialized) {
        LOG_WRN("Audio service already initialized");
        return true;
    }

    LOG_INF("Audio service init");
    LOG_INF("Sample rate: %d Hz, Frame size: %d samples (%d ms)",
            AUDIO_SAMPLE_RATE_HZ, AUDIO_SAMPLES_PER_FRAME, AUDIO_FRAME_DURATION_MS);
    LOG_INF("Max duration: %d ms (%d frames)",
            AUDIO_MAX_DURATION_MS, AUDIO_MAX_FRAMES);

    /* Initialize microphone driver */
    if (!mic_init()) {
        LOG_ERR("Failed to initialize microphone driver");
        return false;
    }

    audio_state.initialized = true;
    audio_state.recording = false;
    audio_state.frame_count = 0;
    audio_state.duration_ms = 0;
    audio_state.new_frame_available = false;
    audio_state.current_frame = NULL;
    audio_state.current_samples = 0;

    return true;
}

bool audio_start_recording(void)
{
    if (!audio_state.initialized) {
        LOG_ERR("Audio service not initialized");
        return false;
    }

    if (audio_state.recording) {
        LOG_WRN("Already recording");
        return true;
    }

    LOG_INF("Starting audio recording");

    /* Reset state */
    audio_state.frame_count = 0;
    audio_state.duration_ms = 0;
    audio_state.new_frame_available = false;
    audio_state.current_frame = NULL;
    audio_state.current_samples = 0;

    /* Start microphone */
    if (!mic_start()) {
        LOG_ERR("Failed to start microphone");
        return false;
    }

    audio_state.recording = true;

    /* Start timer to poll for frames every 10ms */
    k_timer_start(&audio_timer, K_MSEC(10), K_MSEC(10));

    return true;
}

void audio_stop_recording(void)
{
    if (!audio_state.recording) {
        return;
    }

    LOG_INF("Stopping audio recording (duration: %u ms, frames: %u)",
            audio_state.duration_ms, audio_state.frame_count);

    /* Stop timer */
    k_timer_stop(&audio_timer);

    /* Stop microphone */
    mic_stop();

    audio_state.recording = false;
    audio_state.new_frame_available = false;
}

bool audio_has_new_frame(void)
{
    k_mutex_lock(&audio_mutex, K_FOREVER);
    bool result = audio_state.new_frame_available;
    k_mutex_unlock(&audio_mutex);
    return result;
}

bool audio_get_frame(int16_t **pcm, uint16_t *samples)
{
    if (pcm == NULL || samples == NULL) {
        LOG_ERR("Invalid parameters");
        return false;
    }

    k_mutex_lock(&audio_mutex, K_FOREVER);

    if (!audio_state.new_frame_available) {
        k_mutex_unlock(&audio_mutex);
        return false;
    }

    /* Return current frame */
    *pcm = audio_state.current_frame;
    *samples = audio_state.current_samples;

    /* Mark frame as consumed */
    audio_state.new_frame_available = false;

    k_mutex_unlock(&audio_mutex);
    return true;
}

bool audio_is_recording(void)
{
    k_mutex_lock(&audio_mutex, K_FOREVER);
    bool result = audio_state.recording;
    k_mutex_unlock(&audio_mutex);
    return result;
}

uint32_t audio_get_duration_ms(void)
{
    k_mutex_lock(&audio_mutex, K_FOREVER);
    uint32_t result = audio_state.duration_ms;
    k_mutex_unlock(&audio_mutex);
    return result;
}
