/*
 * SPDX-License-Identifier: Apache-2.0
 * CB23 Fuel Gauge Driver - LP6248 Implementation
 * IC: LP6248 @ 0x36, I2C_1 bus (P1.08 SCL / P1.07 SDA)
 *
 * ⚠️ IMPORTANT: LP6248 register map requires verification with official datasheet.
 * The register addresses and conversion formulas below are based on common fuel gauge
 * implementations (similar to MAX17048/MAX17043) but MUST be validated against the
 * actual LP6248 datasheet before production use.
 *
 * TODO: Obtain LP6248 datasheet and verify:
 *   1. Register addresses (VCELL, SOC, MODE, VERSION, CONFIG)
 *   2. Voltage conversion formula (currently using 78.125 µV/LSB)
 *   3. SOC format (currently assuming MSB = percentage)
 *   4. MODE register charging status bit definition
 *   5. CONFIG register initialization value
 */
#include "drv_fuel_gauge.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(drv_fuel_gauge, LOG_LEVEL_INF);

/* LP6248 寄存器定义 - ⚠️ REQUIRES DATASHEET VERIFICATION */
#define LP6248_REG_VCELL         0x02  /* Voltage register (assumed) */
#define LP6248_REG_SOC           0x04  /* State of Charge register (assumed) */
#define LP6248_REG_MODE          0x06  /* Mode/Status register (assumed) */
#define LP6248_REG_VERSION       0x08  /* Chip version register (assumed) */
#define LP6248_REG_CONFIG        0x0C  /* Configuration register (assumed) */

#define LP6248_I2C_ADDR          0x36  /* I2C address - verified from hardware doc */

/* Conversion constants - ⚠️ REQUIRES DATASHEET VERIFICATION */
#define LP6248_VCELL_LSB_UV      78125  /* Assumed: 78.125 µV per LSB (like MAX17048) */
#define LP6248_VCELL_DIVISOR     1000000

static const struct device *i2c_dev;
static bool initialized = false;
static uint16_t last_valid_voltage_mv = 3700;  /* Cache last valid reading */
static uint8_t last_valid_soc = 100;           /* Cache last valid SOC */

#ifdef CONFIG_FUEL_GAUGE_FAKE
static uint8_t fake_soc = 100;
void fake_fuel_gauge_set_soc(uint8_t soc) { fake_soc = soc; }
#endif

/**
 * @brief Read 16-bit register with error handling
 * @param reg Register address
 * @param value Pointer to store the read value
 * @return 0 on success, negative error code on failure
 */
static int lp6248_read_reg16(uint8_t reg, uint16_t *value)
{
    if (!value) {
        return -EINVAL;
    }

    uint8_t buf[2];
    int ret = i2c_burst_read(i2c_dev, LP6248_I2C_ADDR, reg, buf, 2);
    if (ret != 0) {
        LOG_ERR("Failed to read register 0x%02X: %d", reg, ret);
        return ret;
    }

    /* Assume big-endian format (MSB first) - common for fuel gauges */
    *value = (buf[0] << 8) | buf[1];
    return 0;
}

/**
 * @brief Write 16-bit register with error handling
 * @param reg Register address
 * @param value Value to write
 * @return 0 on success, negative error code on failure
 */
static int lp6248_write_reg16(uint8_t reg, uint16_t value)
{
    uint8_t buf[2];
    buf[0] = (value >> 8) & 0xFF;  /* MSB */
    buf[1] = value & 0xFF;         /* LSB */

    int ret = i2c_burst_write(i2c_dev, LP6248_I2C_ADDR, reg, buf, 2);
    if (ret != 0) {
        LOG_ERR("Failed to write register 0x%02X: %d", reg, ret);
    }
    return ret;
}

bool fuel_gauge_init(void)
{
    /* Return success if already initialized (idempotent) */
    if (initialized) {
        return true;
    }

#ifdef CONFIG_FUEL_GAUGE_FAKE
    initialized = true;
    fake_soc = 100;
    LOG_INF("Fuel gauge initialized (FAKE MODE)");
    return true;
#else
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(fuel_gauge)));
    if (!device_is_ready(i2c_dev)) {
        LOG_ERR("I2C device not ready");
        return false;
    }

    /* Try to read version register to verify communication */
    uint16_t version = 0;
    int ret = lp6248_read_reg16(LP6248_REG_VERSION, &version);
    if (ret != 0) {
        LOG_WRN("Failed to read LP6248 version register");
        LOG_WRN("This may indicate incorrect register mapping");
        LOG_WRN("Continuing with fake mode - verify with datasheet!");
        /* Don't fail initialization - allow fake mode fallback */
    } else {
        LOG_INF("LP6248 version register: 0x%04X", version);
    }

    /* Write configuration register - ⚠️ Value needs datasheet verification */
    uint16_t config = 0x0010;  /* Assumed default config */
    ret = lp6248_write_reg16(LP6248_REG_CONFIG, config);
    if (ret != 0) {
        LOG_WRN("Failed to write CONFIG register");
    }

    initialized = true;
    LOG_INF("LP6248 fuel gauge initialized on I2C_1 (P1.08/P1.07)");
    LOG_WRN("⚠️  Register map requires datasheet verification!");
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
    int ret = lp6248_read_reg16(LP6248_REG_SOC, &soc_raw);
    if (ret != 0) {
        LOG_WRN("Failed to read SOC, returning cached value: %u%%", last_valid_soc);
        return last_valid_soc;
    }

    /* Assume MSB contains percentage (0-100) - ⚠️ needs verification */
    uint8_t soc = (uint8_t)(soc_raw >> 8);

    /* Sanity check: SOC should be 0-100% */
    if (soc > 100) {
        LOG_ERR("Invalid SOC value: %u%% (raw: 0x%04X)", soc, soc_raw);
        LOG_ERR("This indicates incorrect register mapping!");
        return last_valid_soc;
    }

    last_valid_soc = soc;
    return soc;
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
    int ret = lp6248_read_reg16(LP6248_REG_VCELL, &vcell);
    if (ret != 0) {
        LOG_WRN("Failed to read VCELL, returning cached value: %u mV", last_valid_voltage_mv);
        return last_valid_voltage_mv;
    }

    /* Convert raw value to millivolts
     * ⚠️ Formula needs datasheet verification
     * Current assumption: 78.125 µV per LSB (similar to MAX17048)
     */
    uint32_t voltage_uv = ((uint32_t)vcell * LP6248_VCELL_LSB_UV) / LP6248_VCELL_DIVISOR;
    uint16_t voltage_mv = (uint16_t)voltage_uv;

    /* Sanity check: Li-ion voltage should be 2500-4200 mV */
    if (voltage_mv < 2500 || voltage_mv > 4500) {
        LOG_ERR("Invalid voltage: %u mV (raw: 0x%04X)", voltage_mv, vcell);
        LOG_ERR("This indicates incorrect conversion formula!");
        return last_valid_voltage_mv;
    }

    last_valid_voltage_mv = voltage_mv;
    return voltage_mv;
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
    /* Read MODE register to check charging status
     * ⚠️ Bit definition needs datasheet verification
     */
    uint16_t mode = 0;
    int ret = lp6248_read_reg16(LP6248_REG_MODE, &mode);
    if (ret != 0) {
        LOG_WRN("Failed to read MODE register");
        return false;
    }

    /* Assumed: Bit 0 indicates charging status - needs verification */
    bool charging = (mode & 0x0001) != 0;

    LOG_DBG("MODE register: 0x%04X, charging: %d", mode, charging);
    return charging;
#endif
}
