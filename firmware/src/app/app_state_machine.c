/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB App State Machine Implementation
 */

#include "app_state_machine.h"
#include <stddef.h>
#include "../drivers/drv_log.h"
#include "../services/light_service.h"
#include "../services/audio_service.h"
#include "../services/rms_service.h"
#include "../services/export_service.h"

#ifdef CONFIG_ZTEST
#include "fake_motion_service.h"
#else
#include "../services/motion_service.h"
#endif

/* State machine context */
typedef struct {
    app_state_t state;
    uint32_t state_enter_tick;
    float integrated_angle_deg;
    uint32_t tick_counter;
} app_ctx_t;

static app_ctx_t g_app_ctx;

/* Timing constants (in 10ms ticks) */
#define CONFIRM_WINDOW_TIMEOUT_TICKS    (300)   /* 3 seconds */
#define RECORDING_TIMEOUT_TICKS         (1000)  /* 10 seconds */

/* Rotation threshold for confirmation */
#define CONFIRM_ROTATION_THRESHOLD_DEG  (45.0f)

/* Forward declarations */
static void state_transition(app_state_t new_state);
static void handle_idle_state(void);
static void handle_confirm_window_state(void);
static void handle_recording_state(void);
static void handle_finishing_state(void);
static void handle_export_state(void);

void app_init(void)
{
    g_app_ctx.state = APP_IDLE;
    g_app_ctx.state_enter_tick = 0;
    g_app_ctx.integrated_angle_deg = 0.0f;
    g_app_ctx.tick_counter = 0;

    /* Initialize services */
    audio_service_init();
    export_service_init();

    log_info("[APP] State machine init ok");
}

void app_tick_10ms(void)
{
    g_app_ctx.tick_counter++;

    /* Update export service tick counter for timestamps */
    export_tick(g_app_ctx.tick_counter);

    switch (g_app_ctx.state) {
    case APP_IDLE:
        handle_idle_state();
        break;
    case APP_CONFIRM_WINDOW:
        handle_confirm_window_state();
        break;
    case APP_RECORDING:
        handle_recording_state();
        break;
    case APP_FINISHING:
        handle_finishing_state();
        break;
    case APP_EXPORT:
        handle_export_state();
        break;
    default:
        log_info("[APP] Unknown state, resetting to IDLE");
        state_transition(APP_IDLE);
        break;
    }
}

app_state_t app_get_state(void)
{
    return g_app_ctx.state;
}

static void state_transition(app_state_t new_state)
{
    if (g_app_ctx.state == new_state) {
        return;
    }

    log_info("[APP] State transition: %d -> %d", g_app_ctx.state, new_state);

    g_app_ctx.state = new_state;
    g_app_ctx.state_enter_tick = g_app_ctx.tick_counter;
    g_app_ctx.integrated_angle_deg = 0.0f;

    /* Mark state transition event for export */
    switch (new_state) {
    case APP_IDLE:
        export_mark_event("idle");
        light_set_mode(LIGHT_OFF);
        break;
    case APP_CONFIRM_WINDOW:
        export_mark_event("confirm");
        light_set_mode(LIGHT_BREATH);
#ifndef CONFIG_ZTEST
        motion_reset_angle();
#else
        fake_motion_reset();
#endif
        break;
    case APP_RECORDING:
        export_mark_event("recording");
        light_set_mode(LIGHT_RMS_RESONANCE);
        /* Reset RMS filter state for new recording */
        rms_service_reset();
        /* Start audio recording */
        audio_start_recording();
        break;
    case APP_FINISHING:
        export_mark_event("finishing");
        light_finish_and_fadeout();
        /* Stop audio recording and record summary */
        audio_stop_recording();
        uint32_t duration_ms = audio_get_duration_ms();
        uint32_t bytes = duration_ms * 8 * 2;  /* 8kHz * 16-bit (2 bytes) */
        export_audio_summary(bytes, duration_ms);
        break;
    case APP_EXPORT:
        export_mark_event("export");
        light_flash_white(100);
        break;
    }
}

static void handle_idle_state(void)
{
#ifdef CONFIG_ZTEST
    bool double_tap = fake_motion_get_double_tap();
#else
    /* Real motion service will be used here in Task 6 */
    bool double_tap = false;
#endif

    if (double_tap) {
        state_transition(APP_CONFIRM_WINDOW);
    }
}

static void handle_confirm_window_state(void)
{
    uint32_t elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;

#ifdef CONFIG_ZTEST
    float delta_angle = fake_motion_get_delta_angle();
#else
    /* Real motion service will be used here in Task 6 */
    float delta_angle = 0.0f;
#endif

    g_app_ctx.integrated_angle_deg += delta_angle;

    /* Check for rotation confirmation */
    if (g_app_ctx.integrated_angle_deg >= CONFIRM_ROTATION_THRESHOLD_DEG) {
        state_transition(APP_RECORDING);
        return;
    }

    /* Check for timeout */
    if (elapsed_ticks >= CONFIRM_WINDOW_TIMEOUT_TICKS) {
        state_transition(APP_IDLE);
    }
}

static void handle_recording_state(void)
{
    uint32_t elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;

    /* Process audio frames and update RMS feedback */
    if (audio_has_new_frame()) {
        int16_t *pcm = NULL;
        uint16_t samples = 0;

        if (audio_get_frame(&pcm, &samples)) {
            /* Compute RMS from audio frame */
            float rms = rms_compute(pcm, samples);

            /* Apply lowpass filter for smooth response */
            float smooth_rms = rms_lowpass(rms);

            /* Convert to brightness and update LED */
            uint8_t brightness = rms_to_brightness(smooth_rms);
            light_update_resonance(brightness);

            /* Push RMS value to export service */
            export_push_rms(smooth_rms);
        }
    }

    /* Check for recording timeout */
    if (elapsed_ticks >= RECORDING_TIMEOUT_TICKS) {
        state_transition(APP_FINISHING);
    }
}

static void handle_finishing_state(void)
{
    /* Wait for fade to complete */
    if (light_finish_done()) {
        state_transition(APP_EXPORT);
    }
}

static void handle_export_state(void)
{
    /* Flush export data on first entry */
    if (!export_done()) {
        export_flush();
    }

    /* Wait for export to complete, then return to idle */
    if (export_done()) {
        state_transition(APP_IDLE);
    }
}
