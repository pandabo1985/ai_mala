/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Unit tests for RMS Service
 */

#include <zephyr/ztest.h>
#include "rms_service.h"
#include <math.h>

/* Test: Zero signal returns zero RMS */
ZTEST(rms_service, test_zero_signal_returns_zero)
{
    int16_t pcm[4] = {0, 0, 0, 0};
    float rms = rms_compute(pcm, 4);
    zassert_equal((int)rms, 0, "Zero signal should return zero RMS");
}

/* Test: Constant signal maps to nonzero brightness */
ZTEST(rms_service, test_constant_signal_maps_to_nonzero_brightness)
{
    int16_t pcm[4] = {1000, 1000, 1000, 1000};
    float rms = rms_compute(pcm, 4);
    uint8_t brightness = rms_to_brightness(rms);
    zassert_true(brightness > 0, "Constant signal should map to nonzero brightness");
}

/* Test: NULL pointer handling */
ZTEST(rms_service, test_null_pointer_returns_zero)
{
    float rms = rms_compute(NULL, 10);
    zassert_equal((int)rms, 0, "NULL pointer should return zero RMS");
}

/* Test: Zero samples returns zero */
ZTEST(rms_service, test_zero_samples_returns_zero)
{
    int16_t pcm[4] = {100, 200, 300, 400};
    float rms = rms_compute(pcm, 0);
    zassert_equal((int)rms, 0, "Zero samples should return zero RMS");
}

/* Test: RMS computation accuracy */
ZTEST(rms_service, test_rms_computation_accuracy)
{
    /* Test with known values: [3, 4] should give RMS = 5 */
    int16_t pcm[2] = {3, 4};
    float rms = rms_compute(pcm, 2);
    float expected = sqrtf((9.0f + 16.0f) / 2.0f); /* sqrt(12.5) = 3.535... */
    zassert_within((int)(rms * 100), (int)(expected * 100), 1,
                   "RMS computation should be accurate");
}

/* Test: Negative values handled correctly */
ZTEST(rms_service, test_negative_values)
{
    int16_t pcm[4] = {-100, 100, -100, 100};
    float rms = rms_compute(pcm, 4);
    zassert_true(rms > 0, "RMS of negative values should be positive");
    zassert_equal((int)rms, 100, "RMS should be 100");
}

/* Test: Lowpass filter smoothing */
ZTEST(rms_service, test_lowpass_filter_smoothing)
{
    /* First call initializes filter */
    float rms1 = rms_lowpass(100.0f);

    /* Second call should show smoothing effect */
    float rms2 = rms_lowpass(100.0f);

    /* Filter should converge toward input value */
    zassert_true(rms2 > rms1, "Lowpass filter should smooth toward input");
}

/* Test: Brightness clamping at maximum */
ZTEST(rms_service, test_brightness_clamping_max)
{
    /* Very large RMS value should clamp to 255 */
    float large_rms = 10000.0f;
    uint8_t brightness = rms_to_brightness(large_rms);
    zassert_equal(brightness, 255, "Brightness should clamp to 255");
}

/* Test: Brightness clamping at minimum */
ZTEST(rms_service, test_brightness_clamping_min)
{
    /* Negative RMS (shouldn't happen, but test defensive code) */
    float negative_rms = -100.0f;
    uint8_t brightness = rms_to_brightness(negative_rms);
    zassert_equal(brightness, 0, "Negative RMS should clamp to 0");
}

/* Test: Brightness scaling */
ZTEST(rms_service, test_brightness_scaling)
{
    /* Test that brightness increases with RMS */
    float rms1 = 100.0f;
    float rms2 = 200.0f;

    uint8_t brightness1 = rms_to_brightness(rms1);
    uint8_t brightness2 = rms_to_brightness(rms2);

    zassert_true(brightness2 > brightness1,
                 "Higher RMS should produce higher brightness");
}

/* Test: Large sample buffer */
ZTEST(rms_service, test_large_sample_buffer)
{
    int16_t pcm[256];

    /* Fill with alternating values */
    for (int i = 0; i < 256; i++) {
        pcm[i] = (i % 2) ? 500 : -500;
    }

    float rms = rms_compute(pcm, 256);
    zassert_true(rms > 0, "Large buffer should compute valid RMS");
    zassert_equal((int)rms, 500, "RMS should be 500");
}

/* Test suite setup */
static void *rms_service_setup(void)
{
    return NULL;
}

ZTEST_SUITE(rms_service, NULL, rms_service_setup, NULL, NULL, NULL);
