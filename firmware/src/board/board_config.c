/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Board Configuration Implementation
 */

#include "board_config.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(board, LOG_LEVEL_INF);

/*
 * Board configuration with placeholder pin assignments.
 * These will be updated when hardware team provides final pinmap.
 *
 * Current placeholder assignments:
 * - RGB LED: P0.13, P0.14, P0.15 (PWM capable pins)
 * - IMU I2C: P0.26 (SDA), P0.27 (SCL)
 * - IMU INT: P0.16
 * - Mic PDM: P0.31 (CLK), P0.02 (DIN)
 */
static const board_config_t g_board_config = {
    .led_r_pin = 13,      /* P0.13 - Red LED (PWM0 CH0) */
    .led_g_pin = 14,      /* P0.14 - Green LED (PWM0 CH1) */
    .led_b_pin = 15,      /* P0.15 - Blue LED (PWM0 CH2) */
    .imu_scl_pin = 27,    /* P0.27 - I2C0 SCL */
    .imu_sda_pin = 26,    /* P0.26 - I2C0 SDA */
    .imu_int_pin = 16,    /* P0.16 - IMU interrupt */
    .mic_clk_pin = 31,    /* P0.31 - PDM CLK */
    .mic_data_pin = 2,    /* P0.02 - PDM DIN */
    .use_rtt_log = true,  /* Use RTT for development */
};

void board_init(void)
{
    /* Early board initialization */
    /* GPIO and peripheral initialization is handled by device tree */

    LOG_INF("[BOOT] board init ok");
}

const board_config_t *board_get_config(void)
{
    return &g_board_config;
}
