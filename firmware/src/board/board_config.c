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
 * 真实引脚分配（来源：CB23 原理图 + IC清单文档 37）：
 * - RGB LED:   P0.30(R), P0.29(G), P0.28(B)  — PWM0 CH0/1/2
 * - IMU I2C0:  P1.08(SDA), P1.09(SCL)        — i2c0
 * - IMU INT:   P0.12(INT1), P0.13(INT2)
 * - Mic PDM:   P0.24(CLK), P1.00(DIN)        — pdm0
 * - Fuel I2C1: P0.20(SDA), P0.21(SCL)        — i2c1
 * - ALRT:      P0.22
 * - SWD:       P0.25(SWDIO), P0.26(SWDCLK)
 * - UART:      P0.06(TX), P0.08(RX)
 */
static const board_config_t g_board_config = {
    .led_r_pin = 30,      /* P0.30 - Red LED (PWM0 CH0) */
    .led_g_pin = 29,      /* P0.29 - Green LED (PWM0 CH1) */
    .led_b_pin = 28,      /* P0.28 - Blue LED (PWM0 CH2) */
    .imu_scl_pin = 9,     /* P1.09 - I2C0 SCL */
    .imu_sda_pin = 8,     /* P1.08 - I2C0 SDA */
    .imu_int_pin = 12,    /* P0.12 - IMU interrupt */
    .mic_clk_pin = 24,    /* P0.24 - PDM CLK */
    .mic_data_pin = 0,    /* P1.00 - PDM DIN */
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
