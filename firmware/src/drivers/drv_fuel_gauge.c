/*
 * SPDX-License-Identifier: Apache-2.0
 * CB23 Fuel Gauge Driver — Skeleton Implementation
 * IC: MAX17048 @ 0x36, I2C1 bus (P0.20/P0.21), ALRT: P0.22
 */
#include "drv_fuel_gauge.h"
#include <zephyr/drivers/i2c.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(drv_fuel_gauge, LOG_LEVEL_INF);

#define FUEL_GAUGE_ADDR  DT_REG_ADDR(DT_NODELABEL(fuel_gauge))  /* 0x36 */

static const struct device *i2c1_dev;
static bool initialized = false;

bool fuel_gauge_init(void)
{
    i2c1_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(fuel_gauge)));
    if (!device_is_ready(i2c1_dev)) {
        LOG_WRN("Fuel gauge I2C bus not ready — running without battery monitor");
        return false;  /* 不阻断启动 */
    }
    /* TODO: 读芯片版本寄存器做存活检查（型号确认后实现） */
    initialized = true;
    LOG_INF("Fuel gauge init ok (skeleton)");
    return true;
}

uint8_t fuel_gauge_get_soc(void)
{
    if (!initialized) {
        return 100;  /* 骨架：返回满电 */
    }
    /* TODO: 读 SOC 寄存器（MAX17048 = 0x04），转换为百分比 */
    /* NOTE: 真实实现必须将返回值 clamp 到 0-100 范围 */
    return 100;
}

bool fuel_gauge_get_alert(void)
{
    if (!initialized) {
        return false;
    }
    /* TODO: 读 ALRT GPIO（P0.22）电平或状态寄存器 */
    return false;
}

void fuel_gauge_clear_alert(void)
{
    /* TODO: 清除告警标志 */
}
