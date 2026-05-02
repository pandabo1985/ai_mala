/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB RMS Service Implementation
 */

#include "rms_service.h"
#include <stddef.h>
#include <math.h>

/* Lowpass filter coefficient (alpha = 0.3 for smoothing) */
#define RMS_LOWPASS_ALPHA 0.3f

/* RMS to brightness scaling factor */
#define RMS_BRIGHTNESS_SCALE 0.08f

/* Maximum brightness value */
#define MAX_BRIGHTNESS 255

/* Static state for lowpass filter */
static float rms_filtered = 0.0f;

float rms_compute(int16_t *pcm, uint16_t samples)
{
    if (pcm == NULL || samples == 0) {
        return 0.0f;
    }

    float sum = 0.0f;
    for (uint16_t index = 0; index < samples; index++) {
        float x = (float)pcm[index];
        sum += x * x;
    }

    return sqrtf(sum / samples);
}

float rms_lowpass(float rms)
{
    /* First-order lowpass filter: y[n] = alpha * x[n] + (1 - alpha) * y[n-1] */
    rms_filtered = RMS_LOWPASS_ALPHA * rms + (1.0f - RMS_LOWPASS_ALPHA) * rms_filtered;
    return rms_filtered;
}

uint8_t rms_to_brightness(float rms)
{
    /* Scale RMS to brightness range */
    float brightness_float = rms * RMS_BRIGHTNESS_SCALE;

    /* Clamp to valid brightness range */
    if (brightness_float > MAX_BRIGHTNESS) {
        brightness_float = MAX_BRIGHTNESS;
    } else if (brightness_float < 0.0f) {
        brightness_float = 0.0f;
    }

    return (uint8_t)brightness_float;
}

void rms_service_reset(void)
{
    rms_filtered = 0.0f;
}
