/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Test stub for the single-wire LED driver.
 */

#include "drv_led_strip.h"

void led_init(void)
{
}

void led_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    (void)r;
    (void)g;
    (void)b;
}

void led_set_brightness(uint8_t brightness)
{
    (void)brightness;
}

void led_off(void)
{
}

void led_toggle_for_test(void)
{
}
