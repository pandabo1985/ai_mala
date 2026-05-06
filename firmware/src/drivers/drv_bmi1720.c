/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB BMI1720 IMU Driver Implementation
 *
 * Supports both fake mode for testing and real hardware I2C communication.
 */

#include "drv_bmi1720.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(drv_bmi1720, LOG_LEVEL_INF);

/* BMI1720 register definitions */
#define BMI1720_REG_CHIP_ID       0x00
#define BMI1720_REG_GYR_DATA_X    0x0C
#define BMI1720_REG_INT_STATUS    0x1D
#define BMI1720_REG_GYR_CONF      0x42
#define BMI1720_REG_INT1_IO_CTRL  0x53

/* BMI1720 chip ID value */
#define BMI1720_CHIP_ID_VALUE     0x1B

/* BMI1720 I2C address */
#define BMI1720_I2C_ADDR          0x68

/* Gyro sensitivity: 16.4 LSB/(deg/s) for ±2000 deg/s range */
#define GYRO_SENSITIVITY          16.4f

/* Static state */
static const struct device *i2c_dev;
static bool initialized = false;

#ifdef CONFIG_BMI1720_FAKE
/* Fake IMU state for testing */
static float fake_gyro_x = 0.0f;
static float fake_gyro_y = 0.0f;
static float fake_gyro_z = 0.0f;
static bool fake_double_tap = false;

void fake_imu_set_gyro(float gx, float gy, float gz)
{
    fake_gyro_x = gx;
    fake_gyro_y = gy;
    fake_gyro_z = gz;
}

void fake_imu_set_gyro_z(float gz)
{
    fake_gyro_z = gz;
}

void fake_imu_set_double_tap(bool tap)
{
    fake_double_tap = tap;
}

void fake_imu_reset(void)
{
    fake_gyro_x = 0.0f;
    fake_gyro_y = 0.0f;
    fake_gyro_z = 0.0f;
    fake_double_tap = false;
}
#endif

bool imu_init(void)
{
    /* Return success if already initialized (idempotent) */
    if (initialized) {
        return true;
    }

#ifdef CONFIG_BMI1720_FAKE
    /* Fake initialization always succeeds */
    initialized = true;
    fake_imu_reset();
    return true;
#else
    /* Check if device tree node exists */
    #if !DT_NODE_EXISTS(DT_NODELABEL(imu))
        LOG_ERR("IMU device tree node 'imu' not found");
        LOG_ERR("Please add it to your board DTS or enable CONFIG_BMI1720_FAKE");
        return false;
    #endif

    /* Get I2C device from devicetree */
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(imu)));
    if (!device_is_ready(i2c_dev)) {
        LOG_ERR("I2C device not ready");
        return false;
    }

    /* Verify chip ID */
    uint8_t chip_id = 0;
    if (i2c_reg_read_byte(i2c_dev, BMI1720_I2C_ADDR,
                          BMI1720_REG_CHIP_ID, &chip_id) != 0) {
        LOG_ERR("Failed to read chip ID");
        return false;
    }
    if (chip_id != BMI1720_CHIP_ID_VALUE) {
        LOG_ERR("Invalid chip ID: 0x%02X (expected 0x%02X)",
                chip_id, BMI1720_CHIP_ID_VALUE);
        return false;
    }

    /* Configure gyroscope: ODR 50Hz, ±2000°/s (optimized for power) */
    if (i2c_reg_write_byte(i2c_dev, BMI1720_I2C_ADDR,
                           BMI1720_REG_GYR_CONF, 0xA8) != 0) {
        LOG_ERR("Failed to configure gyroscope");
        return false;
    }

    /* Enable INT1: push-pull output, active high */
    if (i2c_reg_write_byte(i2c_dev, BMI1720_I2C_ADDR,
                           BMI1720_REG_INT1_IO_CTRL, 0x0A) != 0) {
        LOG_ERR("Failed to configure INT1");
        return false;
    }

    initialized = true;
    LOG_INF("IMU initialized successfully");
    return true;
#endif
}

bool imu_read_chip_id(uint8_t *chip_id)
{
    if (!initialized || chip_id == NULL) {
        return false;
    }

#ifdef CONFIG_BMI1720_FAKE
    /* Return expected chip ID */
    *chip_id = BMI1720_CHIP_ID_VALUE;
    return true;
#else
    return i2c_reg_read_byte(i2c_dev, BMI1720_I2C_ADDR,
                             BMI1720_REG_CHIP_ID, chip_id) == 0;
#endif
}

bool imu_read_gyro(float *gx, float *gy, float *gz)
{
    if (!initialized || gx == NULL || gy == NULL || gz == NULL) {
        return false;
    }

#ifdef CONFIG_BMI1720_FAKE
    /* Return fake gyro values */
    *gx = fake_gyro_x;
    *gy = fake_gyro_y;
    *gz = fake_gyro_z;
    return true;
#else
    /* Read 6 bytes of gyro data (X, Y, Z as 16-bit values) */
    uint8_t buf[6] = {0};
    if (i2c_burst_read(i2c_dev, BMI1720_I2C_ADDR,
                       BMI1720_REG_GYR_DATA_X, buf, 6) != 0) {
        return false;
    }

    /* Convert raw data to deg/s using little-endian conversion */
    int16_t raw_x = sys_get_le16(&buf[0]);
    int16_t raw_y = sys_get_le16(&buf[2]);
    int16_t raw_z = sys_get_le16(&buf[4]);

    *gx = (float)raw_x / GYRO_SENSITIVITY;
    *gy = (float)raw_y / GYRO_SENSITIVITY;
    *gz = (float)raw_z / GYRO_SENSITIVITY;

    return true;
#endif
}

bool imu_is_double_tap(void)
{
    if (!initialized) {
        return false;
    }

#ifdef CONFIG_BMI1720_FAKE
    /* Return and clear fake tap flag */
    bool tap = fake_double_tap;
    fake_double_tap = false;
    return tap;
#else
    /* Read interrupt status register */
    uint8_t status = 0;
    if (i2c_reg_read_byte(i2c_dev, BMI1720_I2C_ADDR,
                          BMI1720_REG_INT_STATUS, &status) != 0) {
        return false;
    }

    /* Check double tap bit (bit 2) */
    return (status & BIT(2)) != 0;
#endif
}
