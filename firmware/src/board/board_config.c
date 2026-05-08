/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Board Configuration Implementation
 */

#include "board_config.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(board, LOG_LEVEL_INF);

BUILD_ASSERT(IS_ENABLED(CONFIG_LOG_BACKEND_RTT),
             "cb23_nrf54l15 requires RTT logging because UART pins are unavailable");
BUILD_ASSERT(!IS_ENABLED(CONFIG_UART_CONSOLE),
             "cb23_nrf54l15 must not enable UART console; P1.12 is LED DIN");

/* 23AB_02 V2 pin summary: see docs/hardware/23AB_02_circuit_analysis.md. */
static const board_config_t g_board_config = {
    .led_din_pin = 12,    /* P1.12 - single-wire LED DIN */
    .imu_scl_pin = 1,     /* P2.01 - I2C_0 SCL */
    .imu_sda_pin = 5,     /* P2.05 - I2C_0 SDA */
    .mic_clk_pin = 6,     /* P1.06 - PDM CLK */
    .mic_data_pin = 10,   /* P2.10 - PDM DIN */
    .fuel_scl_pin = 8,    /* P1.08 - I2C_1 SCL */
    .fuel_sda_pin = 7,    /* P1.07 - I2C_1 SDA */
    .use_rtt_log = true,  /* UART pins are unavailable; use RTT for diagnostics */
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
