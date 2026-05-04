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

/* Sine lookup table (256 entries, 0-255 representing 0-2π) */
static const uint8_t sin_lut_u8[256] = {
    128, 131, 134, 137, 140, 143, 146, 149, 152, 155, 158, 162, 165, 167, 170, 173,
    176, 179, 182, 185, 188, 190, 193, 196, 198, 201, 203, 206, 208, 211, 213, 215,
    218, 220, 222, 224, 226, 228, 230, 232, 234, 235, 237, 238, 240, 241, 243, 244,
    245, 246, 248, 249, 250, 250, 251, 252, 253, 253, 254, 254, 254, 255, 255, 255,
    255, 255, 255, 255, 254, 254, 254, 253, 253, 252, 251, 250, 250, 249, 248, 246,
    245, 244, 243, 241, 240, 238, 237, 235, 234, 232, 230, 228, 226, 224, 222, 220,
    218, 215, 213, 211, 208, 206, 203, 201, 198, 196, 193, 190, 188, 185, 182, 179,
    176, 173, 170, 167, 165, 162, 158, 155, 152, 149, 146, 143, 140, 137, 134, 131,
    128, 124, 121, 118, 115, 112, 109, 106, 103, 100,  97,  93,  90,  88,  85,  82,
     79,  76,  73,  70,  67,  65,  62,  59,  57,  54,  52,  49,  47,  44,  42,  40,
     37,  35,  33,  31,  29,  27,  25,  23,  21,  20,  18,  17,  15,  14,  12,  11,
     10,   9,   7,   6,   5,   5,   4,   3,   2,   2,   1,   1,   1,   0,   0,   0,
      0,   0,   0,   0,   1,   1,   1,   2,   2,   3,   4,   5,   5,   6,   7,   9,
     10,  11,  12,  14,  15,  17,  18,  20,  21,  23,  25,  27,  29,  31,  33,  35,
     37,  40,  42,  44,  47,  49,  52,  54,  57,  59,  62,  65,  67,  70,  73,  76,
     79,  82,  85,  88,  90,  93,  97, 100, 103, 106, 109, 112, 115, 118, 121, 124
};

/* Fast sine using lookup table */
static uint8_t fast_sin_u8(uint16_t angle_256)
{
    return sin_lut_u8[angle_256 & 0xFF];
}

/* Breathing effect parameters */
#define BREATH_PERIOD_MS 3000U
#define BREATH_COLOR_R 80    /* Reduced from 100 for power saving */
#define BREATH_COLOR_G 120   /* Reduced from 150 for power saving */
#define BREATH_COLOR_B 200   /* Reduced from 255 for power saving */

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

    /* Calculate phase as 0-255 (representing 0-2π) */
    uint16_t phase_256 = (time_ms * 256) / BREATH_PERIOD_MS;

    /* Use lookup table for fast sine calculation */
    return fast_sin_u8(phase_256);
}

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
