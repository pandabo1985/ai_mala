/*
 * SPDX-License-Identifier: Apache-2.0
 * CB23 Fuel Gauge Driver — Interface
 * IC: MAX17048 (addr 0x36, I2C1: P0.20/P0.21, ALRT: P0.22)
 * 型号待硬件确认，骨架先返回固定值
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

bool    fuel_gauge_init(void);        /* 初始化，校验芯片应答 */
uint8_t fuel_gauge_get_soc(void);     /* 电量百分比 0-100 */
bool    fuel_gauge_get_alert(void);   /* 低电量告警（true=告警） */
void    fuel_gauge_clear_alert(void); /* 清除告警标志 */
