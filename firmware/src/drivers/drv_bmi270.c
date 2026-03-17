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

/* BMI270 I2C address and registers */
#define BMI270_I2C_ADDR         0x68
#define BMI270_CHIP_ID_REG      0x00
#define BMI270_CHIP_ID_VALUE    0x24
#define BMI270_GYRO_X_LSB       0x12
#define BMI270_GYRO_X_MSB       0x13
#define BMI270_GYRO_Y_LSB       0x14
#define BMI270_GYRO_Y_MSB       0x15
#define BMI270_GYRO_Z_LSB       0x16
#define BMI270_GYRO_Z_MSB       0x17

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
    /* TODO: Real I2C initialization
     * 1. Get I2C device binding
     * 2. Verify chip ID
     * 3. Configure gyro range and ODR
     * 4. Enable double tap detection
     */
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
    /* TODO: Real I2C read from gyro data registers
     * 1. Read 6 bytes from GYRO_X_LSB
     * 2. Convert to signed 16-bit values
     * 3. Apply sensitivity scaling
     */
    *gx = 0.0f;
    *gy = 0.0f;
    *gz = 0.0f;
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
    /* TODO: Real I2C read from interrupt status register
     * Check double tap interrupt bit and clear it
     */
    return false;
#endif
}
