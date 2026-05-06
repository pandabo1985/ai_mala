/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Wireless Charger Driver - NU1680 IC
 */

#include "drv_wireless_charger.h"
#include "drv_log.h"
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>

/* NU1680 I2C address */
#define NU1680_I2C_ADDR 0x61

/* NU1680 register addresses
 * NOTE: These are example values based on typical wireless charging ICs
 * Requires NU1680 datasheet for production use
 *
 * Typical wireless charging IC register map:
 * 0x00: Chip ID / Version
 * 0x01: Status register (charging state, faults)
 * 0x02-0x03: Output voltage (16-bit, LSB first)
 * 0x04-0x05: Output current (16-bit, LSB first)
 * 0x06: Temperature
 * 0x10: Control register
 */
#define NU1680_REG_CHIP_ID      0x00
#define NU1680_REG_STATUS       0x01
#define NU1680_REG_VOUT_LSB     0x02
#define NU1680_REG_VOUT_MSB     0x03
#define NU1680_REG_IOUT_LSB     0x04
#define NU1680_REG_IOUT_MSB     0x05
#define NU1680_REG_TEMP         0x06
#define NU1680_REG_CONTROL      0x10

/* I2C device */
#define I2C_NODE DT_NODELABEL(i2c22)

#if DT_NODE_HAS_STATUS(I2C_NODE, okay)
static const struct device *i2c_dev = DEVICE_DT_GET(I2C_NODE);
#else
static const struct device *i2c_dev = NULL;
#warning "I2C22 not available, using fake mode"
#endif

static bool initialized = false;

/* Read register from NU1680 */
static int nu1680_read_reg(uint8_t reg, uint8_t *value)
{
    if (!i2c_dev || !device_is_ready(i2c_dev)) {
        return -ENODEV;
    }

    return i2c_reg_read_byte(i2c_dev, NU1680_I2C_ADDR, reg, value);
}

/* Write register to NU1680 */
static int nu1680_write_reg(uint8_t reg, uint8_t value)
{
    if (!i2c_dev || !device_is_ready(i2c_dev)) {
        return -ENODEV;
    }

    return i2c_reg_write_byte(i2c_dev, NU1680_I2C_ADDR, reg, value);
}

/* Initialize wireless charger */
bool wireless_charger_init(void)
{
    /* Return success if already initialized (idempotent) */
    if (initialized) {
        return true;
    }

    log_info("[WIRELESS] Initializing NU1680 wireless charger");

    if (!i2c_dev) {
        log_warn("[WIRELESS] I2C device not configured");
        log_warn("[WIRELESS] Using fake mode");
        initialized = true;
        return true;
    }

    if (!device_is_ready(i2c_dev)) {
        log_error("[WIRELESS] I2C device not ready");
        return false;
    }

    /* Try to read chip ID or status register */
    uint8_t status;
    int ret = nu1680_read_reg(NU1680_REG_CHIP_ID, &status);
    if (ret < 0) {
        log_warn("[WIRELESS] Failed to communicate with NU1680 (err %d)", ret);
        log_warn("[WIRELESS] Chip may not be present, using fake mode");
        initialized = true;
        return true;
    }

    log_info("[WIRELESS] NU1680 detected, status: 0x%02X", status);
    initialized = true;
    return true;
}

/* Get wireless charging status */
wireless_status_t wireless_charger_get_status(void)
{
    if (!initialized) {
        return WIRELESS_STATUS_ERROR;
    }

    /* Fake mode */
    if (!i2c_dev || !device_is_ready(i2c_dev)) {
        return WIRELESS_STATUS_NO_POWER;
    }

    uint8_t status;
    int ret = nu1680_read_reg(NU1680_REG_STATUS, &status);
    if (ret < 0) {
        log_error("[WIRELESS] Failed to read status");
        return WIRELESS_STATUS_ERROR;
    }

    /* Parse status register (example logic, update with actual datasheet) */
    if (status & 0x80) {
        return WIRELESS_STATUS_FOREIGN_OBJECT;
    } else if (status & 0x40) {
        return WIRELESS_STATUS_FULL;
    } else if (status & 0x20) {
        return WIRELESS_STATUS_CHARGING;
    } else {
        return WIRELESS_STATUS_NO_POWER;
    }
}

/* Check if wireless power available */
bool wireless_charger_has_power(void)
{
    wireless_status_t status = wireless_charger_get_status();
    return status == WIRELESS_STATUS_CHARGING ||
           status == WIRELESS_STATUS_FULL;
}

/* Get received power */
uint16_t wireless_charger_get_power_mw(void)
{
    if (!initialized || !i2c_dev || !device_is_ready(i2c_dev)) {
        return 0;
    }

    uint8_t vout_lsb, vout_msb, iout_lsb, iout_msb;

    /* Read 16-bit voltage (LSB first) */
    if (nu1680_read_reg(NU1680_REG_VOUT_LSB, &vout_lsb) < 0) {
        return 0;
    }
    if (nu1680_read_reg(NU1680_REG_VOUT_MSB, &vout_msb) < 0) {
        return 0;
    }

    /* Read 16-bit current (LSB first) */
    if (nu1680_read_reg(NU1680_REG_IOUT_LSB, &iout_lsb) < 0) {
        return 0;
    }
    if (nu1680_read_reg(NU1680_REG_IOUT_MSB, &iout_msb) < 0) {
        return 0;
    }

    /* Combine bytes into 16-bit values */
    uint16_t vout_raw = (vout_msb << 8) | vout_lsb;
    uint16_t iout_raw = (iout_msb << 8) | iout_lsb;

    /* Calculate power (example formula, requires NU1680 datasheet for production)
     * Scaling factors are typical values for wireless charging ICs
     */
    uint16_t voltage_mv = vout_raw * 2;   /* Example: 2mV per LSB */
    uint16_t current_ma = iout_raw * 1;   /* Example: 1mA per LSB */

    return (voltage_mv * current_ma) / 1000;
}

/* Get temperature */
int8_t wireless_charger_get_temperature(void)
{
    if (!initialized || !i2c_dev || !device_is_ready(i2c_dev)) {
        return 25;  /* Default room temperature */
    }

    uint8_t temp;

    if (nu1680_read_reg(NU1680_REG_TEMP, &temp) < 0) {
        return 25;
    }

    /* Convert to Celsius (example formula, update with actual datasheet) */
    return (int8_t)temp - 40;  /* Example: offset by 40 */
}

/* Enable/disable wireless charging */
bool wireless_charger_enable(bool enable)
{
    if (!initialized || !i2c_dev || !device_is_ready(i2c_dev)) {
        log_warn("[WIRELESS] Cannot control charger in fake mode");
        return false;
    }

    uint8_t control = enable ? 0x01 : 0x00;

    int ret = nu1680_write_reg(NU1680_REG_CONTROL, control);
    if (ret < 0) {
        log_error("[WIRELESS] Failed to %s charging", enable ? "enable" : "disable");
        return false;
    }

    log_info("[WIRELESS] Wireless charging %s", enable ? "enabled" : "disabled");
    return true;
}

/* Dump all registers for debugging */
void wireless_charger_dump_registers(void)
{
    if (!initialized) {
        log_error("[WIRELESS] Driver not initialized");
        return;
    }

    if (!i2c_dev || !device_is_ready(i2c_dev)) {
        log_warn("[WIRELESS] I2C device not ready, cannot dump registers");
        return;
    }

    log_info("[WIRELESS] NU1680 Register dump:");
    for (uint8_t reg = 0x00; reg <= 0x10; reg++) {
        uint8_t value;
        int ret = nu1680_read_reg(reg, &value);
        if (ret == 0) {
            log_info("[WIRELESS]   Reg 0x%02X = 0x%02X", reg, value);
        } else {
            log_warn("[WIRELESS]   Reg 0x%02X read failed", reg);
        }
    }
}
