/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Test stubs for app-state service dependencies.
 */

#include "audio_service.h"
#include "export_service.h"
#include "rms_service.h"
#include <stddef.h>

static bool recording;
static bool export_complete;
static uint32_t recording_duration_ms;

bool audio_service_init(void)
{
    recording = false;
    recording_duration_ms = 0;
    return true;
}

bool audio_start_recording(void)
{
    recording = true;
    recording_duration_ms = 0;
    return true;
}

void audio_stop_recording(void)
{
    recording = false;
}

bool audio_has_new_frame(void)
{
    return false;
}

bool audio_get_frame(int16_t **pcm, uint16_t *samples)
{
    if (pcm != NULL) {
        *pcm = NULL;
    }
    if (samples != NULL) {
        *samples = 0;
    }
    return false;
}

bool audio_is_recording(void)
{
    return recording;
}

uint32_t audio_get_duration_ms(void)
{
    return recording_duration_ms;
}

float rms_compute(int16_t *pcm, uint16_t samples)
{
    (void)pcm;
    (void)samples;
    return 0.0f;
}

float rms_lowpass(float rms)
{
    return rms;
}

uint8_t rms_to_brightness(float rms)
{
    (void)rms;
    return 0;
}

void rms_service_reset(void)
{
}

void export_service_init(void)
{
    export_complete = true;
}

void export_push_rms(float rms)
{
    (void)rms;
}

void export_mark_event(const char *event_name)
{
    (void)event_name;
}

void export_audio_summary(uint32_t bytes, uint32_t duration_ms)
{
    (void)bytes;
    recording_duration_ms = duration_ms;
    export_complete = false;
}

void export_flush(void)
{
    export_complete = true;
}

bool export_done(void)
{
    return export_complete;
}

void export_tick(uint32_t tick)
{
    (void)tick;
}
