/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Unit tests for App State Machine
 */

#include <zephyr/ztest.h>
#include "app_state_machine.h"
#include "fake_motion_service.h"
#include "light_service.h"

/* Test setup - runs before each test */
static void *app_state_machine_setup(void)
{
    return NULL;
}

/* Test teardown - runs before each test */
static void app_state_machine_before(void *fixture)
{
    ARG_UNUSED(fixture);
    fake_motion_reset();
    app_init();
}

/* Test: Initial state is IDLE */
ZTEST(app_state_machine, test_initial_state_is_idle)
{
    zassert_equal(app_get_state(), APP_IDLE, "Initial state should be IDLE");
}

/* Test: IDLE -> CONFIRM_WINDOW on double tap */
ZTEST(app_state_machine, test_idle_to_confirm_on_double_tap)
{
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW,
                  "Should transition to CONFIRM_WINDOW on double tap");
}

/* Test: CONFIRM_WINDOW -> RECORDING on 45 degree rotation */
ZTEST(app_state_machine, test_confirm_to_recording_on_45_degree_rotation)
{
    /* Transition to CONFIRM_WINDOW */
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW, NULL);

    /* Rotate 50 degrees (above threshold) */
    fake_motion_set_delta_angle(50.0f);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_RECORDING,
                  "Should transition to RECORDING on 45+ degree rotation");
}

/* Test: CONFIRM_WINDOW -> IDLE on timeout */
ZTEST(app_state_machine, test_confirm_to_idle_on_timeout)
{
    /* Transition to CONFIRM_WINDOW */
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW, NULL);

    /* Wait for timeout (300 ticks = 3 seconds) */
    for (int i = 0; i < 300; i++) {
        app_tick_10ms();
    }

    zassert_equal(app_get_state(), APP_IDLE,
                  "Should transition to IDLE after timeout");
}

/* Test: RECORDING -> FINISHING after 10 seconds */
ZTEST(app_state_machine, test_recording_to_finishing_after_10_seconds)
{
    /* Transition to RECORDING */
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    fake_motion_set_delta_angle(50.0f);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_RECORDING, NULL);

    /* Wait for recording timeout (1000 ticks = 10 seconds) */
    for (int i = 0; i < 1000; i++) {
        app_tick_10ms();
    }

    zassert_equal(app_get_state(), APP_FINISHING,
                  "Should transition to FINISHING after 10 seconds");
}

/* Test: Integrated angle accumulation */
ZTEST(app_state_machine, test_integrated_angle_accumulation)
{
    /* Transition to CONFIRM_WINDOW */
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW, NULL);

    /* Add small angles that accumulate to 45+ degrees */
    for (int i = 0; i < 10; i++) {
        fake_motion_set_delta_angle(5.0f);
        app_tick_10ms();
    }

    zassert_equal(app_get_state(), APP_RECORDING,
                  "Should transition to RECORDING when accumulated angle exceeds 45 degrees");
}

/* Test: No transition without double tap */
ZTEST(app_state_machine, test_no_transition_without_double_tap)
{
    /* Tick without double tap */
    for (int i = 0; i < 10; i++) {
        app_tick_10ms();
    }

    zassert_equal(app_get_state(), APP_IDLE,
                  "Should remain in IDLE without double tap");
}

/* Test: No transition without sufficient rotation */
ZTEST(app_state_machine, test_no_transition_without_sufficient_rotation)
{
    /* Transition to CONFIRM_WINDOW */
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW, NULL);

    /* Rotate less than threshold */
    fake_motion_set_delta_angle(30.0f);
    app_tick_10ms();

    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW,
                  "Should remain in CONFIRM_WINDOW with insufficient rotation");
}

/* Test: State machine tick counter increments */
ZTEST(app_state_machine, test_tick_counter_increments)
{
    app_state_t initial_state = app_get_state();

    /* Tick multiple times */
    for (int i = 0; i < 100; i++) {
        app_tick_10ms();
    }

    /* State should still be IDLE (no events) */
    zassert_equal(app_get_state(), initial_state,
                  "State should remain unchanged without events");
}

/* Test: Multiple state transitions */
ZTEST(app_state_machine, test_multiple_state_transitions)
{
    /* IDLE -> CONFIRM_WINDOW */
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW, NULL);

    /* CONFIRM_WINDOW -> RECORDING */
    fake_motion_set_delta_angle(50.0f);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_RECORDING, NULL);

    /* RECORDING -> FINISHING */
    for (int i = 0; i < 1000; i++) {
        app_tick_10ms();
    }
    zassert_equal(app_get_state(), APP_FINISHING, NULL);
}

/* Test: Confirm window timeout is approximately 3 seconds */
ZTEST(app_state_machine, test_confirm_window_timeout_duration)
{
    /* Transition to CONFIRM_WINDOW */
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW, NULL);

    /* Wait 299 ticks - should still be in CONFIRM_WINDOW */
    for (int i = 0; i < 299; i++) {
        app_tick_10ms();
    }
    zassert_equal(app_get_state(), APP_CONFIRM_WINDOW,
                  "Should still be in CONFIRM_WINDOW before timeout");

    /* One more tick should trigger timeout */
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_IDLE,
                  "Should transition to IDLE after timeout");
}

/* Test: Recording duration is approximately 10 seconds */
ZTEST(app_state_machine, test_recording_duration)
{
    /* Transition to RECORDING */
    fake_motion_set_double_tap(true);
    app_tick_10ms();
    fake_motion_set_delta_angle(50.0f);
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_RECORDING, NULL);

    /* Wait 999 ticks - should still be RECORDING */
    for (int i = 0; i < 999; i++) {
        app_tick_10ms();
    }
    zassert_equal(app_get_state(), APP_RECORDING,
                  "Should still be RECORDING before timeout");

    /* One more tick should trigger timeout */
    app_tick_10ms();
    zassert_equal(app_get_state(), APP_FINISHING,
                  "Should transition to FINISHING after 10 seconds");
}

ZTEST_SUITE(app_state_machine, NULL, app_state_machine_setup,
            app_state_machine_before, NULL, NULL);
