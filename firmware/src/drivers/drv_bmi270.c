/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 23AB BMI270 IMU Driver Implementation
 *
 * Stub implementation for BMI270 6-axis IMU.
 * Real I2C communication will be added when hardware is available.
 */

#include "drv_bmi270.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

static const struct device *i2c_dev;
#define BMI270_ADDR  DT_REG_ADDR(DT_NODELABEL(imu))  /* 0x68 */

/* BMI270 I2C address and registers */
#define BMI270_I2C_ADDR         0x68
#define BMI270_CHIP_ID_REG      0x00
#define BMI270_CHIP_ID_VALUE    0x24
#define BMI270_GYRO_X_LSB       0x0C
#define BMI270_GYRO_X_MSB       0x0D
#define BMI270_GYRO_Y_LSB       0x0E
#define BMI270_GYRO_Y_MSB       0x0F
#define BMI270_GYRO_Z_LSB       0x10
#define BMI270_GYRO_Z_MSB       0x11

/* Gyro sensitivity: 16.4 LSB/(deg/s) for ±2000 deg/s range */
#define GYRO_SENSITIVITY        16.4f

/* Static state */
static bool initialized = false;

#ifdef CONFIG_BMI270_FAKE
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
#ifdef CONFIG_BMI270_FAKE
    /* Fake initialization always succeeds */
    initialized = true;
    fake_imu_reset();
    return true;
#else
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(imu)));
    if (!device_is_ready(i2c_dev)) {
        return false;
    }
    uint8_t chip_id = 0;
    if (i2c_reg_read_byte(i2c_dev, BMI270_ADDR, BMI270_CHIP_ID_REG, &chip_id) != 0) {
        return false;
    }
    if (chip_id != BMI270_CHIP_ID_VALUE) {
        return false;
    }
    /* 配置陀螺仪：ODR 100Hz，±2000°/s */
    if (i2c_reg_write_byte(i2c_dev, BMI270_ADDR, 0x42, 0xA9) != 0) {
        return false;
    }
    /* 使能 INT1：推挽输出，高电平有效 */
    if (i2c_reg_write_byte(i2c_dev, BMI270_ADDR, 0x53, 0x0A) != 0) {
        return false;
    }
    initialized = true;
    return true;
#endif
}

bool imu_read_chip_id(uint8_t *chip_id)
{
    if (!initialized || chip_id == NULL) {
        return false;
    }

#ifdef CONFIG_BMI270_FAKE
    /* Return expected chip ID */
    *chip_id = BMI270_CHIP_ID_VALUE;
    return true;
#else
    /* TODO: Real I2C read from CHIP_ID register */
    *chip_id = BMI270_CHIP_ID_VALUE;
    return true;
#endif
}

bool imu_read_gyro(float *gx, float *gy, float *gz)
{
    if (!initialized || gx == NULL || gy == NULL || gz == NULL) {
        return false;
    }

#ifdef CONFIG_BMI270_FAKE
    /* Return fake gyro values */
    *gx = fake_gyro_x;
    *gy = fake_gyro_y;
    *gz = fake_gyro_z;
    return true;
#else
    uint8_t buf[6];
    if (i2c_burst_read(i2c_dev, BMI270_ADDR, BMI270_GYRO_X_LSB, buf, 6) != 0) {
        return false;
    }
    int16_t raw_x = (int16_t)((buf[1] << 8) | buf[0]);
    int16_t raw_y = (int16_t)((buf[3] << 8) | buf[2]);
    int16_t raw_z = (int16_t)((buf[5] << 8) | buf[4]);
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

#ifdef CONFIG_BMI270_FAKE
    /* Return and clear fake tap flag */
    bool tap = fake_double_tap;
    fake_double_tap = false;
    return tap;
#else
    uint8_t status = 0;
    if (i2c_reg_read_byte(i2c_dev, BMI270_ADDR, 0x1D, &status) != 0) {
        return false;
    }
    return (status & BIT(2)) != 0;
#endif
}
