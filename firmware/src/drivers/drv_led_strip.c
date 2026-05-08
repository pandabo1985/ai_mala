/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB single-wire digital LED driver.
 */

#include "drv_led_strip.h"
#include "drv_log.h"

#include <zephyr/devicetree.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/dt-bindings/led/led.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/time_units.h>
#include <zephyr/sys/util.h>

#include <hal/nrf_gpio.h>

#define LED_NODE DT_CHOSEN(zephyr_led_strip)
#define LED_CHAIN_LEN DT_PROP_OR(LED_NODE, chain_length, 1)
#define LED_RESET_DELAY_US DT_PROP_OR(LED_NODE, reset_delay_us, 80)

#define WS2812_T0H_NS 350U
#define WS2812_T0L_NS 800U
#define WS2812_T1H_NS 700U
#define WS2812_T1L_NS 600U

#if DT_NODE_HAS_STATUS(LED_NODE, okay)
#if DT_SAME_NODE(DT_GPIO_CTLR(LED_NODE, gpios), DT_NODELABEL(gpio0))
#define LED_GPIO_PORT_NUM 0
#elif DT_SAME_NODE(DT_GPIO_CTLR(LED_NODE, gpios), DT_NODELABEL(gpio1))
#define LED_GPIO_PORT_NUM 1
#elif DT_SAME_NODE(DT_GPIO_CTLR(LED_NODE, gpios), DT_NODELABEL(gpio2))
#define LED_GPIO_PORT_NUM 2
#else
#error "Unsupported LED GPIO controller"
#endif

BUILD_ASSERT((DT_GPIO_FLAGS(LED_NODE, gpios) & GPIO_ACTIVE_LOW) == 0,
             "Single-wire LED DIN must be active-high");

static const struct gpio_dt_spec led_gpio = GPIO_DT_SPEC_GET(LED_NODE, gpios);
static const uint32_t led_pin_number = NRF_GPIO_PIN_MAP(LED_GPIO_PORT_NUM, DT_GPIO_PIN(LED_NODE, gpios));
static const uint8_t color_mapping[] = DT_PROP(LED_NODE, color_mapping);
BUILD_ASSERT(ARRAY_SIZE(color_mapping) == 3, "LED color-mapping must contain exactly 3 colors");
#else
static const struct gpio_dt_spec led_gpio = {0};
static const uint32_t led_pin_number;
static const uint8_t color_mapping[] = {
    LED_COLOR_ID_GREEN,
    LED_COLOR_ID_RED,
    LED_COLOR_ID_BLUE,
};
#endif

static bool initialized;
static uint8_t current_r;
static uint8_t current_g;
static uint8_t current_b;
static uint8_t current_brightness = 255;

static void delay_ns(uint32_t ns)
{
    uint32_t start = k_cycle_get_32();
    uint32_t cycles_to_wait = k_ns_to_cyc_ceil32(ns);

    while ((uint32_t)(k_cycle_get_32() - start) < cycles_to_wait) {
    }
}

static void send_bit(bool one)
{
    nrf_gpio_pin_set(led_pin_number);
    delay_ns(one ? WS2812_T1H_NS : WS2812_T0H_NS);
    nrf_gpio_pin_clear(led_pin_number);
    delay_ns(one ? WS2812_T1L_NS : WS2812_T0L_NS);
}

static void send_byte(uint8_t value)
{
    for (int bit = 7; bit >= 0; bit--) {
        send_bit((value & BIT(bit)) != 0);
    }
}

static uint8_t color_value(uint8_t color_id, uint8_t r, uint8_t g, uint8_t b)
{
    switch (color_id) {
    case LED_COLOR_ID_RED:
        return r;
    case LED_COLOR_ID_GREEN:
        return g;
    case LED_COLOR_ID_BLUE:
        return b;
    default:
        return 0;
    }
}

static uint8_t scale(uint8_t value)
{
    return (uint8_t)(((uint16_t)value * current_brightness) / 255U);
}

static void led_flush(void)
{
    if (!initialized) {
        return;
    }

    uint8_t r = scale(current_r);
    uint8_t g = scale(current_g);
    uint8_t b = scale(current_b);
    unsigned int key = irq_lock();

    for (size_t i = 0; i < LED_CHAIN_LEN; i++) {
        for (size_t color = 0; color < ARRAY_SIZE(color_mapping); color++) {
            send_byte(color_value(color_mapping[color], r, g, b));
        }
    }

    irq_unlock(key);
    k_busy_wait(LED_RESET_DELAY_US);
}

void led_init(void)
{
    if (initialized) {
        return;
    }

    if (!led_gpio.port) {
        log_warn("[LED] Single-wire LED node not configured");
        return;
    }

    if (!device_is_ready(led_gpio.port)) {
        log_error("[LED] GPIO device not ready");
        return;
    }

    int ret = gpio_pin_configure_dt(&led_gpio, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) {
        log_error("[LED] Failed to configure DIN pin: %d", ret);
        return;
    }

    initialized = true;
    led_off();
    log_info("[LED] Single-wire LED initialized on pin %u", led_gpio.pin);
}

void led_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    current_r = r;
    current_g = g;
    current_b = b;
    led_flush();
}

void led_set_brightness(uint8_t brightness)
{
    current_brightness = brightness;
    led_flush();
}

void led_off(void)
{
    current_r = 0;
    current_g = 0;
    current_b = 0;
    led_flush();
}

void led_toggle_for_test(void)
{
    static bool on;

    on = !on;
    if (on) {
        led_set_rgb(32, 32, 32);
    } else {
        led_off();
    }
}
