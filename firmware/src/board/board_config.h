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
 * Contains the 23AB_02 V2 pin summary used by services that need board
 * metadata. Runtime peripheral binding is still handled by devicetree.
 */
typedef struct {
    uint32_t led_din_pin;    /**< Single-wire LED DIN pin number on GPIO port 1 */
    uint32_t imu_scl_pin;    /**< IMU I2C SCL pin */
    uint32_t imu_sda_pin;    /**< IMU I2C SDA pin */
    uint32_t mic_clk_pin;    /**< Microphone PDM clock pin */
    uint32_t mic_data_pin;   /**< Microphone PDM data pin */
    uint32_t fuel_scl_pin;   /**< Fuel gauge I2C SCL pin */
    uint32_t fuel_sda_pin;   /**< Fuel gauge I2C SDA pin */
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
