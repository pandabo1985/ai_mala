/*
 * SPDX-License-Identifier: Apache-2.0
 * CB23 Fuel Gauge Driver — Interface
 * IC: LP6248 (addr 0x36, I2C_1: P1.08 SCL / P1.07 SDA)
 */
#ifndef DRV_FUEL_GAUGE_H
#define DRV_FUEL_GAUGE_H

#include <stdbool.h>
#include <stdint.h>

bool fuel_gauge_init(void);
uint8_t fuel_gauge_get_soc(void);
uint16_t fuel_gauge_get_voltage_mv(void);
bool fuel_gauge_is_charging(void);

#ifdef CONFIG_FUEL_GAUGE_FAKE
void fake_fuel_gauge_set_soc(uint8_t soc);
#endif

#endif /* DRV_FUEL_GAUGE_H */
