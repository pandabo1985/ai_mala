/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Fake Motion Service Implementation for Unit Testing
 */

#include "fake_motion_service.h"

static bool g_double_tap_detected = false;
static float g_delta_angle_deg = 0.0f;

void fake_motion_set_double_tap(bool detected)
{
    g_double_tap_detected = detected;
}

bool fake_motion_get_double_tap(void)
{
    bool result = g_double_tap_detected;
    /* Clear after reading (one-shot behavior) */
    g_double_tap_detected = false;
    return result;
}

void fake_motion_set_delta_angle(float angle_deg)
{
    g_delta_angle_deg = angle_deg;
}

float fake_motion_get_delta_angle(void)
{
    float result = g_delta_angle_deg;
    /* Clear after reading (one-shot behavior) */
    g_delta_angle_deg = 0.0f;
    return result;
}

void fake_motion_reset(void)
{
    g_double_tap_detected = false;
    g_delta_angle_deg = 0.0f;
}
