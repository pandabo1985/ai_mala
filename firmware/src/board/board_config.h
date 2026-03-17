/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB Board Configuration Header
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Board configuration structure
 *
 * Contains pin mappings and configuration for the 23AB board.
 * Pin numbers are placeholders and will be updated when hardware team
 * provides the final pinmap.
 */
typedef struct {
    uint32_t led_r_pin;      /**< Red LED GPIO pin */
    uint32_t led_g_pin;      /**< Green LED GPIO pin */
    uint32_t led_b_pin;      /**< Blue LED GPIO pin */
    uint32_t imu_scl_pin;    /**< IMU I2C SCL pin */
    uint32_t imu_sda_pin;    /**< IMU I2C SDA pin */
    uint32_t imu_int_pin;    /**< IMU interrupt pin */
    uint32_t mic_clk_pin;    /**< Microphone PDM clock pin */
    uint32_t mic_data_pin;   /**< Microphone PDM data pin */
    bool use_rtt_log;        /**< Use RTT for logging (vs UART) */
} board_config_t;

/**
 * @brief Initialize board hardware
 *
 * Performs early board initialization including GPIO setup.
 * Prints "[BOOT] board init ok" on success.
 */
void board_init(void);

/**
 * @brief Get board configuration
 *
 * @return Pointer to read-only board configuration structure
 */
const board_config_t *board_get_config(void);
