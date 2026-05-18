/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Unit tests for motion service
 */

#include <zephyr/ztest.h>
#include "motion_service.h"

/* Fake IMU control functions (defined in drv_bmi1720.c) */
extern void fake_imu_set_gyro(float gx, float gy, float gz);
extern void fake_imu_set_gyro_z(float gz);
extern void fake_imu_set_double_tap(bool tap);
extern void fake_imu_reset(void);

static void complete_gyro_calibration(void)
{
    fake_imu_set_gyro_z(0.0f);
    for (int i = 0; i < 100; i++) {
        motion_service_update();
    }
    motion_reset_angle();
}

/* Test setup and teardown */
static void motion_service_setup(void *fixture)
{
    ARG_UNUSED(fixture);

    fake_imu_reset();
    zassert_true(motion_service_init(), "Motion service init failed");
    complete_gyro_calibration();
}

static void motion_service_teardown(void *fixture)
{
    ARG_UNUSED(fixture);

    fake_imu_reset();
}

/* Test: Delta angle matches gyro sample integration */
ZTEST(motion_service, test_delta_angle_matches_gyro_sample)
{
    /* Set gyro Z to 100 deg/s */
    fake_imu_set_gyro_z(100.0f);

    /* Update motion service (dt = 0.01s) */
    motion_service_update();

    /* Expected angle = 100 * 0.01 = 1.0 degree */
    float angle = motion_get_delta_angle_deg();
    zassert_true(angle > 0.0f, "Angle should be positive");
    zassert_true(angle >= 0.9f && angle <= 1.1f,
                 "Angle should be ~1.0 deg, got %f", angle);
}

/* Test: Reverse rotation detected */
ZTEST(motion_service, test_reverse_rotation_detected)
{
    /* Rotate in positive direction */
    fake_imu_set_gyro_z(100.0f);
    motion_service_update();

    /* Check no reverse rotation yet */
    zassert_false(motion_has_reverse_rotation(),
                  "Should not detect reverse rotation yet");

    /* Rotate in negative direction */
    fake_imu_set_gyro_z(-100.0f);
    motion_service_update();

    /* Should detect reverse rotation */
    zassert_true(motion_has_reverse_rotation(),
                 "Should detect reverse rotation");
}

/* Test: Angle accumulation over multiple updates */
ZTEST(motion_service, test_angle_accumulation)
{
    /* Set constant gyro rate */
    fake_imu_set_gyro_z(50.0f);

    /* Update 10 times (10 * 0.01s = 0.1s) */
    for (int i = 0; i < 10; i++) {
        motion_service_update();
    }

    /* Expected angle = 50 * 0.1 = 5.0 degrees */
    float angle = motion_get_delta_angle_deg();
    zassert_true(angle >= 4.5f && angle <= 5.5f,
                 "Angle should be ~5.0 deg, got %f", angle);
}

/* Test: Angle reset clears accumulator */
ZTEST(motion_service, test_angle_reset)
{
    /* Accumulate some angle */
    fake_imu_set_gyro_z(100.0f);
    motion_service_update();

    float angle_before = motion_get_delta_angle_deg();
    zassert_true(angle_before > 0.0f, "Should have accumulated angle");

    /* Reset angle */
    motion_reset_angle();

    float angle_after = motion_get_delta_angle_deg();
    zassert_equal(angle_after, 0.0f, "Angle should be reset to 0");
}

/* Test: Reverse rotation flag cleared on reset */
ZTEST(motion_service, test_reverse_rotation_reset)
{
    /* Create reverse rotation */
    fake_imu_set_gyro_z(100.0f);
    motion_service_update();
    fake_imu_set_gyro_z(-100.0f);
    motion_service_update();

    zassert_true(motion_has_reverse_rotation(),
                 "Should detect reverse rotation");

    /* Reset */
    motion_reset_angle();

    zassert_false(motion_has_reverse_rotation(),
                  "Reverse rotation flag should be cleared");
}

/* Test: Double tap detection */
ZTEST(motion_service, test_double_tap_detection)
{
    /* No tap initially */
    zassert_false(motion_get_double_tap(), "Should not detect tap initially");

    /* Trigger fake double tap */
    fake_imu_set_double_tap(true);

    /* Should detect tap */
    zassert_true(motion_get_double_tap(), "Should detect double tap");

    /* Tap flag should be cleared after reading */
    zassert_false(motion_get_double_tap(), "Tap flag should be cleared");
}

/* Test: Small gyro values below threshold don't trigger reverse detection */
ZTEST(motion_service, test_small_gyro_no_reverse)
{
    /* Small positive rotation */
    fake_imu_set_gyro_z(2.0f);
    motion_service_update();

    /* Small negative rotation (below threshold) */
    fake_imu_set_gyro_z(-2.0f);
    motion_service_update();

    /* Should not detect reverse rotation (below threshold) */
    zassert_false(motion_has_reverse_rotation(),
                  "Small gyro values should not trigger reverse detection");
}

/* Test: Negative to positive rotation also detected */
ZTEST(motion_service, test_reverse_rotation_negative_to_positive)
{
    /* Start with negative rotation */
    fake_imu_set_gyro_z(-100.0f);
    motion_service_update();

    /* Switch to positive rotation */
    fake_imu_set_gyro_z(100.0f);
    motion_service_update();

    /* Should detect reverse rotation */
    zassert_true(motion_has_reverse_rotation(),
                 "Should detect negative to positive reverse rotation");
}

/* Test suite definition */
ZTEST_SUITE(motion_service, NULL, NULL, motion_service_setup,
            motion_service_teardown, NULL);
