/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Light Service Implementation
 */

#include "light_service.h"
#include "../drivers/drv_led_strip.h"
#include "../drivers/drv_log.h"
#include <zephyr/kernel.h>
#include <math.h>

/* Simple sine approximation for minimal libc */
static float simple_sin(float x)
{
    /* Normalize to [0, 2*PI] */
    const float PI = 3.14159265f;
    const float TWO_PI = 6.28318531f;

    while (x < 0) x += TWO_PI;
    while (x > TWO_PI) x -= TWO_PI;

    /* Taylor series approximation: sin(x) ≈ x - x^3/6 + x^5/120 */
    if (x > PI) {
        x -= PI;
        float x2 = x * x;
        float x3 = x2 * x;
        float x5 = x3 * x2;
        return -(x - x3/6.0f + x5/120.0f);
    } else {
        float x2 = x * x;
        float x3 = x2 * x;
        float x5 = x3 * x2;
        return x - x3/6.0f + x5/120.0f;
    }
}

/* Breathing effect parameters */
#define BREATH_PERIOD_MS 3000U
#define BREATH_COLOR_R 100
#define BREATH_COLOR_G 150
#define BREATH_COLOR_B 255

/* Flash parameters */
#define FLASH_COLOR_R 255
#define FLASH_COLOR_G 255
#define FLASH_COLOR_B 255

/* Fade out parameters */
#define FADE_DURATION_MS 2000U

/* Tick interval (must match main loop) */
#define TICK_INTERVAL_MS 10U

/* Service state */
static light_mode_t current_mode = LIGHT_OFF;
static uint32_t tick_counter = 0;
static uint8_t resonance_brightness = 0;
static uint32_t flash_remaining_ms = 0;
static uint32_t fade_elapsed_ms = 0;
static bool fade_complete = false;

/**
 * @brief Calculate sine wave breathing brightness
 *
 * Returns brightness value (0-255) based on current tick.
 */
static uint8_t calculate_breath_brightness(void)
{
    uint32_t time_ms = tick_counter * TICK_INTERVAL_MS;
    float phase = (2.0f * 3.14159265f * time_ms) / BREATH_PERIOD_MS;
    float sine_val = simple_sin(phase);

    /* Map sine wave [-1, 1] to brightness [30, 255] */
    /* Minimum brightness of 30 to keep LED visible */
    uint8_t brightness = (uint8_t)(30 + (sine_val + 1.0f) * 112.5f);

    return brightness;
}

/**
 * @brief Update LED based on current mode
 */
static void update_led_state(void)
{
    switch (current_mode) {
        case LIGHT_OFF:
            led_off();
            break;

        case LIGHT_BREATH:
            {
                uint8_t brightness = calculate_breath_brightness();
                led_set_rgb(BREATH_COLOR_R, BREATH_COLOR_G, BREATH_COLOR_B);
                led_set_brightness(brightness);
            }
            break;

        case LIGHT_FLASH_WHITE:
            if (flash_remaining_ms > 0) {
                led_set_rgb(FLASH_COLOR_R, FLASH_COLOR_G, FLASH_COLOR_B);
                led_set_brightness(255);

                if (flash_remaining_ms >= TICK_INTERVAL_MS) {
                    flash_remaining_ms -= TICK_INTERVAL_MS;
                } else {
                    flash_remaining_ms = 0;
                }
            } else {
                /* Flash complete, return to off */
                current_mode = LIGHT_OFF;
                led_off();
            }
            break;

        case LIGHT_RMS_RESONANCE:
            /* Brightness is updated via light_update_resonance() */
            led_set_rgb(BREATH_COLOR_R, BREATH_COLOR_G, BREATH_COLOR_B);
            led_set_brightness(resonance_brightness);
            break;

        case LIGHT_FINISH_FADE:
            {
                fade_elapsed_ms += TICK_INTERVAL_MS;

                if (fade_elapsed_ms >= FADE_DURATION_MS) {
                    /* Fade complete */
                    led_off();
                    fade_complete = true;
                } else {
                    /* Calculate fade brightness (linear fade from 255 to 0) */
                    uint32_t remaining = FADE_DURATION_MS - fade_elapsed_ms;
                    uint8_t brightness = (uint8_t)((remaining * 255) / FADE_DURATION_MS);

                    led_set_rgb(BREATH_COLOR_R, BREATH_COLOR_G, BREATH_COLOR_B);
                    led_set_brightness(brightness);
                }
            }
            break;

        default:
            led_off();
            break;
    }
}

void light_service_init(void)
{
    led_init();
    current_mode = LIGHT_OFF;
    tick_counter = 0;
    resonance_brightness = 0;
    flash_remaining_ms = 0;
    fade_elapsed_ms = 0;
    fade_complete = false;

    log_info("[LIGHT] Service init ok");
}

void light_service_tick(void)
{
    tick_counter++;
    update_led_state();
}

void light_set_mode(light_mode_t mode)
{
    if (mode != current_mode) {
        current_mode = mode;
        tick_counter = 0;

        /* Reset mode-specific state */
        switch (mode) {
            case LIGHT_BREATH:
                log_info("[LIGHT] Mode: BREATH");
                break;

            case LIGHT_RMS_RESONANCE:
                resonance_brightness = 0;
                log_info("[LIGHT] Mode: RMS_RESONANCE");
                break;

            case LIGHT_FINISH_FADE:
                fade_elapsed_ms = 0;
                fade_complete = false;
                log_info("[LIGHT] Mode: FINISH_FADE");
                break;

            case LIGHT_OFF:
                log_info("[LIGHT] Mode: OFF");
                led_off();
                break;

            default:
                break;
        }
    }
}

light_mode_t light_service_get_mode(void)
{
    return current_mode;
}

void light_update_resonance(uint8_t brightness)
{
    resonance_brightness = brightness;
}

void light_flash_white(uint32_t duration_ms)
{
    flash_remaining_ms = duration_ms;
    light_set_mode(LIGHT_FLASH_WHITE);
    log_info("[LIGHT] Flash white: %u ms", duration_ms);
}

void light_finish_and_fadeout(void)
{
    light_set_mode(LIGHT_FINISH_FADE);
}

bool light_finish_done(void)
{
    return fade_complete;
}
