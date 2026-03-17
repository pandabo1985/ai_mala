/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB LED PWM Driver Implementation
 */

#include "drv_led_pwm.h"
#include "drv_log.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/pwm.h>

/* PWM resolution: 12-bit (0-4095) */
#define PWM_MAX_VALUE 4095U
#define PWM_PERIOD_US 1000U  /* 1kHz PWM frequency */

/* Current RGB state (0-255 range) */
static uint8_t current_r = 0;
static uint8_t current_g = 0;
static uint8_t current_b = 0;
static uint8_t current_brightness = 255;

/* PWM device nodes - using devicetree aliases */
static const struct pwm_dt_spec pwm_r = PWM_DT_SPEC_GET_OR(DT_ALIAS(pwm_led_r), {0});
static const struct pwm_dt_spec pwm_g = PWM_DT_SPEC_GET_OR(DT_ALIAS(pwm_led_g), {0});
static const struct pwm_dt_spec pwm_b = PWM_DT_SPEC_GET_OR(DT_ALIAS(pwm_led_b), {0});

/**
 * @brief Convert 8-bit color value to 12-bit PWM duty cycle
 *
 * Applies brightness scaling and converts to PWM pulse width.
 */
static uint32_t color_to_pwm(uint8_t color, uint8_t brightness)
{
    uint32_t scaled = ((uint32_t)color * brightness) / 255;
    return (scaled * PWM_MAX_VALUE) / 255;
}

void led_init(void)
{
    bool all_ready = true;

    if (!pwm_r.dev || !device_is_ready(pwm_r.dev)) {
        log_warn("PWM LED R not ready");
        all_ready = false;
    }

    if (!pwm_g.dev || !device_is_ready(pwm_g.dev)) {
        log_warn("PWM LED G not ready");
        all_ready = false;
    }

    if (!pwm_b.dev || !device_is_ready(pwm_b.dev)) {
        log_warn("PWM LED B not ready");
        all_ready = false;
    }

    if (all_ready) {
        log_info("[LED] PWM init ok");
        led_off();
    } else {
        log_error("[LED] PWM init failed - check devicetree");
    }
}

void led_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    current_r = r;
    current_g = g;
    current_b = b;

    uint32_t pwm_r_val = color_to_pwm(r, current_brightness);
    uint32_t pwm_g_val = color_to_pwm(g, current_brightness);
    uint32_t pwm_b_val = color_to_pwm(b, current_brightness);

    if (pwm_r.dev) {
        pwm_set_pulse_dt(&pwm_r, (pwm_r_val * PWM_PERIOD_US) / PWM_MAX_VALUE);
    }

    if (pwm_g.dev) {
        pwm_set_pulse_dt(&pwm_g, (pwm_g_val * PWM_PERIOD_US) / PWM_MAX_VALUE);
    }

    if (pwm_b.dev) {
        pwm_set_pulse_dt(&pwm_b, (pwm_b_val * PWM_PERIOD_US) / PWM_MAX_VALUE);
    }
}

void led_set_brightness(uint8_t brightness)
{
    current_brightness = brightness;
    /* Re-apply current RGB with new brightness */
    led_set_rgb(current_r, current_g, current_b);
}

void led_off(void)
{
    current_r = 0;
    current_g = 0;
    current_b = 0;

    if (pwm_r.dev) {
        pwm_set_pulse_dt(&pwm_r, 0);
    }

    if (pwm_g.dev) {
        pwm_set_pulse_dt(&pwm_g, 0);
    }

    if (pwm_b.dev) {
        pwm_set_pulse_dt(&pwm_b, 0);
    }
}
