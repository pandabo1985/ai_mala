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
#define FINISHING_TIMEOUT_TICKS         (300)   /* 3 seconds */
#define EXPORT_TIMEOUT_TICKS            (500)   /* 5 seconds */

/* Rotation threshold for confirmation */
#define CONFIRM_ROTATION_THRESHOLD_DEG  (45.0f)

/* Forward declarations */
static void state_transition(app_state_t new_state);
static void handle_idle_state(void);
static void handle_confirm_window_state(void);
static void handle_recording_state(void);
static void handle_finishing_state(void);
static void handle_export_state(void);
static bool detect_anomaly(void);
static void force_recovery(void);

bool app_init(void)
{
    g_app_ctx.state = APP_IDLE;
    g_app_ctx.state_enter_tick = 0;
    g_app_ctx.integrated_angle_deg = 0.0f;
    g_app_ctx.tick_counter = 0;

    /* Initialize services */
    if (!audio_service_init()) {
        log_error("[APP] Audio service init failed");
        return false;
    }

    export_service_init();

#ifndef CONFIG_ZTEST
    /* Initialize motion service */
    if (!motion_service_init()) {
        log_error("[APP] Motion service init failed");
        return false;
    }
#endif

    log_info("[APP] State machine init ok");
    return true;
}

void app_tick_10ms(void)
{
    g_app_ctx.tick_counter++;

    /* Anomaly detection and recovery */
    if (detect_anomaly()) {
        log_error("[APP] Anomaly detected, forcing recovery");
        force_recovery();
        return;
    }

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
    /* Real motion service: update and check for double tap */
    motion_service_update();
    bool double_tap = motion_get_double_tap();
#endif

    if (double_tap) {
        state_transition(APP_CONFIRM_WINDOW);
    }
}

static void handle_confirm_window_state(void)
{
    /* Use safe time difference calculation to handle overflow */
    uint32_t elapsed_ticks;
    if (g_app_ctx.tick_counter >= g_app_ctx.state_enter_tick) {
        elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    } else {
        /* Handle overflow: tick_counter wrapped around */
        elapsed_ticks = (UINT32_MAX - g_app_ctx.state_enter_tick) + g_app_ctx.tick_counter + 1;
    }

#ifdef CONFIG_ZTEST
    float delta_angle = fake_motion_get_delta_angle();
    g_app_ctx.integrated_angle_deg += delta_angle;
#else
    /* Real motion service: get total angle directly (not delta) */
    motion_service_update();
    float total_angle = motion_get_delta_angle_deg();

    /* Use total angle directly, not accumulate */
    g_app_ctx.integrated_angle_deg = total_angle;

    /* Check for reverse rotation */
    if (motion_has_reverse_rotation()) {
        /* Reverse rotation detected, cancel confirmation */
        state_transition(APP_IDLE);
        return;
    }
#endif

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
    /* Use safe time difference calculation to handle overflow */
    uint32_t elapsed_ticks;
    if (g_app_ctx.tick_counter >= g_app_ctx.state_enter_tick) {
        elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    } else {
        /* Handle overflow: tick_counter wrapped around */
        elapsed_ticks = (UINT32_MAX - g_app_ctx.state_enter_tick) + g_app_ctx.tick_counter + 1;
    }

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
    /* Use safe time difference calculation to handle overflow */
    uint32_t elapsed_ticks;
    if (g_app_ctx.tick_counter >= g_app_ctx.state_enter_tick) {
        elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    } else {
        /* Handle overflow: tick_counter wrapped around */
        elapsed_ticks = (UINT32_MAX - g_app_ctx.state_enter_tick) + g_app_ctx.tick_counter + 1;
    }

    /* Timeout protection */
    if (elapsed_ticks >= FINISHING_TIMEOUT_TICKS) {
        log_warn("[APP] Finishing timeout, forcing to EXPORT");
        state_transition(APP_EXPORT);
        return;
    }

    /* Wait for fade to complete */
    if (light_finish_done()) {
        state_transition(APP_EXPORT);
    }
}

static void handle_export_state(void)
{
    /* Use safe time difference calculation to handle overflow */
    uint32_t elapsed_ticks;
    if (g_app_ctx.tick_counter >= g_app_ctx.state_enter_tick) {
        elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    } else {
        /* Handle overflow: tick_counter wrapped around */
        elapsed_ticks = (UINT32_MAX - g_app_ctx.state_enter_tick) + g_app_ctx.tick_counter + 1;
    }

    /* Timeout protection */
    if (elapsed_ticks >= EXPORT_TIMEOUT_TICKS) {
        log_error("[APP] Export timeout, forcing to IDLE");
        state_transition(APP_IDLE);
        return;
    }

    /* Flush export data on first entry */
    if (!export_done()) {
        export_flush();
    }

    /* Wait for export to complete, then return to idle */
    if (export_done()) {
        state_transition(APP_IDLE);
    }
}

/* Anomaly detection */
static bool detect_anomaly(void)
{
    /* Check state invariants */
    switch (g_app_ctx.state) {
    case APP_RECORDING:
        /* Invariant: audio must be recording in RECORDING state */
        if (!audio_is_recording()) {
            log_error("[APP] Invariant violation: not recording in RECORDING state");
            return true;
        }
        break;
    case APP_IDLE:
        /* Invariant: audio must not be recording in IDLE state */
        if (audio_is_recording()) {
            log_error("[APP] Invariant violation: recording in IDLE state");
            return true;
        }
        break;
    default:
        break;
    }

    /* Check if state has been stuck for too long */
    uint32_t elapsed;
    if (g_app_ctx.tick_counter >= g_app_ctx.state_enter_tick) {
        elapsed = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    } else {
        /* Handle overflow */
        elapsed = (UINT32_MAX - g_app_ctx.state_enter_tick) + g_app_ctx.tick_counter + 1;
    }

    if (elapsed > 6000) {  /* 60 seconds */
        log_error("[APP] State stuck for too long: %u ticks", elapsed);
        return true;
    }

    return false;
}

/* Force recovery to safe state */
static void force_recovery(void)
{
    log_warn("[APP] Forcing recovery to IDLE state");

    /* Stop all services */
    if (audio_is_recording()) {
        audio_stop_recording();
    }

    /* Reset services */
    rms_service_reset();
#ifndef CONFIG_ZTEST
    motion_reset_angle();
#endif

    /* Force to IDLE state */
    g_app_ctx.state = APP_IDLE;
    g_app_ctx.state_enter_tick = g_app_ctx.tick_counter;
    g_app_ctx.integrated_angle_deg = 0.0f;

    /* Set light to off */
    light_set_mode(LIGHT_OFF);

    log_info("[APP] Recovery complete");
}
