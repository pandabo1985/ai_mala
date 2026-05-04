/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Motion Service Implementation
 *
 * Integrates gyroscope data to track rotation angle and detect
 * reverse rotation events.
 */

#include "motion_service.h"
#include "../drivers/drv_bmi1720.h"
#include <zephyr/kernel.h>
#include <math.h>

/* Simple absolute value for float */
static inline float simple_fabs(float x)
{
    return (x < 0.0f) ? -x : x;
}

/* Update rate: 10ms = 0.01s */
#define MOTION_UPDATE_DT_SEC    0.01f

/* Threshold for detecting significant rotation (deg/s) */
#define GYRO_THRESHOLD          5.0f

/* Maximum valid gyro value (deg/s) for ±2000°/s range */
#define GYRO_MAX_VALUE          2000.0f

/* Calibration parameters */
#define CALIBRATION_SAMPLES     100  /* Number of samples for bias calibration */

/* Motion tracking state */
static struct {
    bool initialized;
    float angle_deg;              /* Accumulated rotation angle */
    float last_gyro_z;            /* Previous gyro Z value */
    bool has_reverse_rotation;    /* Reverse rotation detected flag */
    bool last_direction_positive; /* Last rotation direction */
    bool direction_initialized;   /* Has direction been set */
    float gyro_z_bias;            /* Gyro Z-axis bias for drift compensation */
    uint16_t calibration_samples; /* Number of calibration samples collected */
} motion_state = {
    .initialized = false,
    .angle_deg = 0.0f,
    .last_gyro_z = 0.0f,
    .has_reverse_rotation = false,
    .last_direction_positive = true,
    .direction_initialized = false,
    .gyro_z_bias = 0.0f,
    .calibration_samples = 0,
};

bool motion_service_init(void)
{
    if (!imu_init()) {
        return false;
    }

    motion_state.initialized = true;
    motion_state.angle_deg = 0.0f;
    motion_state.last_gyro_z = 0.0f;
    motion_state.has_reverse_rotation = false;
    motion_state.last_direction_positive = true;
    motion_state.direction_initialized = false;

    return true;
}

void motion_service_update(void)
{
    if (!motion_state.initialized) {
        return;
    }

    float gx, gy, gz;
    if (!imu_read_gyro(&gx, &gy, &gz)) {
        return;
    }

    /* Validate gyro data range */
    if (simple_fabs(gz) > GYRO_MAX_VALUE) {
        /* Invalid data, possibly hardware fault */
        return;
    }

    /* Calibration phase: collect samples to estimate bias */
    if (motion_state.calibration_samples < CALIBRATION_SAMPLES) {
        motion_state.gyro_z_bias += gz;
        motion_state.calibration_samples++;
        if (motion_state.calibration_samples == CALIBRATION_SAMPLES) {
            /* Calculate average bias */
            motion_state.gyro_z_bias /= CALIBRATION_SAMPLES;
        }
        return;
    }

    /* Apply bias compensation */
    gz -= motion_state.gyro_z_bias;

    /* Integrate gyro Z-axis to get rotation angle */
    float delta_angle = gz * MOTION_UPDATE_DT_SEC;
    motion_state.angle_deg += delta_angle;

    /* Detect reverse rotation (sign change) */
    if (simple_fabs(gz) > GYRO_THRESHOLD) {
        bool current_direction_positive = (gz > 0.0f);

        if (motion_state.direction_initialized) {
            /* Check for direction reversal */
            if (current_direction_positive != motion_state.last_direction_positive) {
                motion_state.has_reverse_rotation = true;
            }
        } else {
            /* Initialize direction on first significant rotation */
            motion_state.direction_initialized = true;
        }

        motion_state.last_direction_positive = current_direction_positive;
    }

    motion_state.last_gyro_z = gz;
}

float motion_get_delta_angle_deg(void)
{
    return motion_state.angle_deg;
}

bool motion_has_reverse_rotation(void)
{
    return motion_state.has_reverse_rotation;
}

bool motion_get_double_tap(void)
{
    if (!motion_state.initialized) {
        return false;
    }

    return imu_is_double_tap();
}

void motion_reset_angle(void)
{
    motion_state.angle_deg = 0.0f;
    motion_state.has_reverse_rotation = false;
    motion_state.direction_initialized = false;
    /* Keep bias calibration, don't reset it */
}
