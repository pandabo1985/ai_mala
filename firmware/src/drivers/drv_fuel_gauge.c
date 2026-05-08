/*
 * SPDX-License-Identifier: Apache-2.0
 * CB23 Fuel Gauge Driver - LP6248 Implementation
 * IC: LP6248 @ 0x36, I2C_1 bus (P1.08 SCL / P1.07 SDA)
 */
#include "drv_fuel_gauge.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

/* LP6248 寄存器定义 */
#define LP6248_REG_VCELL         0x02
#define LP6248_REG_SOC           0x04
#define LP6248_REG_MODE          0x06
#define LP6248_REG_VERSION       0x08
#define LP6248_REG_CONFIG        0x0C

#define LP6248_I2C_ADDR          0x36

static const struct device *i2c_dev;
static bool initialized = false;

#ifdef CONFIG_FUEL_GAUGE_FAKE
static uint8_t fake_soc = 100;
void fake_fuel_gauge_set_soc(uint8_t soc) { fake_soc = soc; }
#endif

bool fuel_gauge_init(void)
{
    /* Return success if already initialized (idempotent) */
    if (initialized) {
        return true;
    }

#ifdef CONFIG_FUEL_GAUGE_FAKE
    initialized = true;
    fake_soc = 100;
    return true;
#else
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(fuel_gauge)));
    if (!device_is_ready(i2c_dev)) {
        return false;
    }

    uint16_t version = 0;
    if (i2c_burst_read(i2c_dev, LP6248_I2C_ADDR,
                       LP6248_REG_VERSION, (uint8_t*)&version, 2) != 0) {
        return false;
    }

    uint16_t config = 0x0010;
    if (i2c_burst_write(i2c_dev, LP6248_I2C_ADDR,
                        LP6248_REG_CONFIG, (uint8_t*)&config, 2) != 0) {
        return false;
    }

    initialized = true;
    return true;
#endif
}

uint8_t fuel_gauge_get_soc(void)
{
    if (!initialized) {
        return 0;
    }
#ifdef CONFIG_FUEL_GAUGE_FAKE
    return fake_soc;
#else
    uint16_t soc_raw = 0;
    if (i2c_burst_read(i2c_dev, LP6248_I2C_ADDR,
                       LP6248_REG_SOC, (uint8_t*)&soc_raw, 2) != 0) {
        return 0;
    }
    return (uint8_t)(soc_raw >> 8);
#endif
}

uint16_t fuel_gauge_get_voltage_mv(void)
{
    if (!initialized) {
        return 0;
    }
#ifdef CONFIG_FUEL_GAUGE_FAKE
    return 3700;
#else
    uint16_t vcell = 0;
    if (i2c_burst_read(i2c_dev, LP6248_I2C_ADDR,
                       LP6248_REG_VCELL, (uint8_t*)&vcell, 2) != 0) {
        return 0;
    }
    return (vcell * 78125) / 1000000;
#endif
}

bool fuel_gauge_is_charging(void)
{
    if (!initialized) {
        return false;
    }
#ifdef CONFIG_FUEL_GAUGE_FAKE
    return false;
#else
    /* Read MODE register to check charging status */
    uint16_t mode = 0;
    if (i2c_burst_read(i2c_dev, LP6248_I2C_ADDR,
                       LP6248_REG_MODE, (uint8_t*)&mode, 2) != 0) {
        return false;
    }
    /* Bit 0 indicates charging status */
    return (mode & 0x0001) != 0;
#endif
}
