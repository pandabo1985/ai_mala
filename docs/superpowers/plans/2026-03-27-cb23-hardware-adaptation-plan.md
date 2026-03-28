# CB23 硬件适配实现计划

> **For agentic workers:** REQUIRED: Use superpowers:subagent-driven-development (if subagents available) or superpowers:executing-plans to implement this plan. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将 CB23 固件从占位引脚 + 存根驱动，适配为可在真实硬件上运行的完整驱动实现。

**Architecture:** 分五个独立任务自底向上推进：DTS/引脚修正 → BMI270 I2C 驱动 → PDM 驱动 → 电量计骨架驱动 → 构建注册与自检。每个任务均有独立验收点，上层服务（`motion_service`、`audio_service`、`app_state_machine`）零改动。

**Tech Stack:** Zephyr RTOS, nRF52840, I2C (`zephyr/drivers/i2c.h`), DMIC (`zephyr/drivers/audio/dmic.h`), PWM (`zephyr/drivers/pwm.h`), Devicetree

---

## 文件变更清单

| 文件 | 操作 | 说明 |
|------|------|------|
| `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840.dts` | 修改 | 修正全部引脚，删 SPI1，加 I2C1 电量计节点 |
| `firmware/src/board/board_config.c` | 修改 | 更新注释 pinmap |
| `firmware/src/drivers/drv_bmi270.c` | 修改 | 填充真实 I2C 驱动（保留 fake 分支） |
| `firmware/src/drivers/drv_pdm_mic.c` | 修改 | 填充真实 DMIC API 路径（保留 fake 分支） |
| `firmware/src/drivers/drv_fuel_gauge.h` | 新建 | 电量计接口定义 |
| `firmware/src/drivers/drv_fuel_gauge.c` | 新建 | 电量计骨架实现 |
| `firmware/src/app/board_self_test.c` | 修改 | 新增电量计自检项 |
| `firmware/CMakeLists.txt` | 修改 | 注册 `drv_fuel_gauge.c` |
| `firmware/prj.conf` | 修改 | 移除 `CONFIG_SPI` |

---

## Task 1：修正 DTS 引脚配置

**目标**：让设备树与真实硬件 CB23 原理图完全一致，消除 SPI1 与 LED 的引脚冲突。

**Files:**
- Modify: `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840.dts`
- Modify: `firmware/src/board/board_config.c`
- Modify: `firmware/prj.conf`

- [ ] **Step 1.1：删除 SPI1 节点及其 pinctrl**

在 `23ab_nrf52840.dts` 中找到并删除以下节点（SPI1 占用 P0.28-30，与真实 LED 引脚冲突）：
```dts
/* 删除整个 &spi1 { ... }; 节点 */
/* 删除 &pinctrl 中的 spi1_default 和 spi1_sleep 块 */
```
同时在 `prj.conf` 中删除 `CONFIG_SPI=y` 一行。

> **关于电量计 Kconfig**：MAX17048 在 Zephyr/NCS 部分版本通过 DTS `compatible = "maxim,max17048"` 自动启用，无需手动添加 Kconfig。如果编译时出现 `undefined reference` 或 `DT_HAS_COMPAT_STATUS_OKAY` 相关错误，则在 `prj.conf` 中添加：
> ```
> CONFIG_MAX17048=y
> ```
> 以当前 NCS 版本的编译结果为准。

- [ ] **Step 1.2：修正 LED GPIO 引脚（P0.13/14/15 → P0.30/29/28）**

```dts
leds {
    compatible = "gpio-leds";
    led_r: led_0 {
        gpios = <&gpio0 30 GPIO_ACTIVE_LOW>;  /* P0.30 LED_R */
        label = "Red LED";
    };
    led_g: led_1 {
        gpios = <&gpio0 29 GPIO_ACTIVE_LOW>;  /* P0.29 LED_G */
        label = "Green LED";
    };
    led_b: led_2 {
        gpios = <&gpio0 28 GPIO_ACTIVE_LOW>;  /* P0.28 LED_B */
        label = "Blue LED";
    };
};
```
- [ ] **Step 1.3：修正 PWM pinctrl（P0.13/14/15 → P0.30/29/28）**

在 `&pinctrl` 块中修改 `pwm0_default` 和 `pwm0_sleep`：
```dts
pwm0_default: pwm0_default {
    group1 {
        psels = <NRF_PSEL(PWM_OUT0, 0, 30)>,  /* LED_R P0.30 */
                <NRF_PSEL(PWM_OUT1, 0, 29)>,  /* LED_G P0.29 */
                <NRF_PSEL(PWM_OUT2, 0, 28)>;  /* LED_B P0.28 */
    };
};
pwm0_sleep: pwm0_sleep {
    group1 {
        psels = <NRF_PSEL(PWM_OUT0, 0, 30)>,
                <NRF_PSEL(PWM_OUT1, 0, 29)>,
                <NRF_PSEL(PWM_OUT2, 0, 28)>;
        low-power-enable;
    };
};
```

- [ ] **Step 1.4：修正 I2C0 引脚（IMU，P0.26/27 → P1.08/P1.09）并修正 compatible**

```dts
&i2c0 {
    compatible = "nordic,nrf-twi";
    status = "okay";
    pinctrl-0 = <&i2c0_default>;
    pinctrl-1 = <&i2c0_sleep>;
    pinctrl-names = "default", "sleep";
    clock-frequency = <I2C_BITRATE_FAST>;

    imu: bmi270@68 {
        compatible = "bosch,bmi270";  /* 修正：原为 invensense,icm42605 */
        reg = <0x68>;
        int-gpios = <&gpio0 12 GPIO_ACTIVE_HIGH>;  /* INT1=P0.12 */
    };
};

i2c0_default: i2c0_default {
    group1 {
        psels = <NRF_PSEL(TWIM_SDA, 1, 8)>,  /* P1.08 */
                <NRF_PSEL(TWIM_SCL, 1, 9)>;  /* P1.09 */
    };
};
i2c0_sleep: i2c0_sleep {
    group1 {
        psels = <NRF_PSEL(TWIM_SDA, 1, 8)>,
                <NRF_PSEL(TWIM_SCL, 1, 9)>;
        low-power-enable;
    };
};
```

- [ ] **Step 1.5：新增 I2C1 节点（电量计，P0.20/P0.21）**

```dts
&i2c1 {
    compatible = "nordic,nrf-twi";
    status = "okay";
    pinctrl-0 = <&i2c1_default>;
    pinctrl-1 = <&i2c1_sleep>;
    pinctrl-names = "default", "sleep";
    clock-frequency = <I2C_BITRATE_FAST>;

    fuel_gauge: fuel_gauge@36 {
        compatible = "maxim,max17048";  /* 型号待硬件确认，预设 MAX17048 */
        reg = <0x36>;
        alert-gpios = <&gpio0 22 GPIO_ACTIVE_LOW>;  /* P0.22 MAX_ALRT */
    };
};

i2c1_default: i2c1_default {
    group1 {
        psels = <NRF_PSEL(TWIM_SDA, 0, 20)>,  /* P0.20 */
                <NRF_PSEL(TWIM_SCL, 0, 21)>;  /* P0.21 */
    };
};
i2c1_sleep: i2c1_sleep {
    group1 {
        psels = <NRF_PSEL(TWIM_SDA, 0, 20)>,
                <NRF_PSEL(TWIM_SCL, 0, 21)>;
        low-power-enable;
    };
};
```

- [ ] **Step 1.6：修正 PDM pinctrl（P0.31/P0.02 → P0.24/P1.00）**

```dts
pdm0_default: pdm0_default {
    group1 {
        psels = <NRF_PSEL(PDM_CLK, 0, 24)>,  /* P0.24 */
                <NRF_PSEL(PDM_DIN, 1, 0)>;   /* P1.00 */
    };
};
pdm0_sleep: pdm0_sleep {
    group1 {
        psels = <NRF_PSEL(PDM_CLK, 0, 24)>,
                <NRF_PSEL(PDM_DIN, 1, 0)>;
        low-power-enable;
    };
};
```

- [ ] **Step 1.7：更新 board_config.c 注释**

在 `firmware/src/board/board_config.c` 中将注释更新为真实引脚（注释仅为文档，不影响运行时）：
```c
/*
 * 真实引脚分配（来源：CB23 原理图 + IC清单文档 37）：
 * - RGB LED:   P0.30(R), P0.29(G), P0.28(B)  — PWM0 CH0/1/2
 * - IMU I2C0:  P1.08(SDA), P1.09(SCL)        — i2c0
 * - IMU INT:   P0.12(INT1), P0.13(INT2)
 * - Mic PDM:   P0.24(CLK), P1.00(DIN)        — pdm0
 * - Fuel I2C1: P0.20(SDA), P0.21(SCL)        — i2c1
 * - ALRT:      P0.22
 * - SWD:       P0.25(SWDIO), P0.26(SWDCLK)
 * - UART:      P0.06(TX), P0.08(RX)
 */
```

- [ ] **Step 1.8：验证 DTS 能通过 Zephyr 编译**

```bash
cd firmware && west build -b 23ab_nrf52840 -- -DCONFIG_BMI270_FAKE=y -DCONFIG_PDM_MIC_FAKE_MODE=y 2>&1 | tail -20
```
预期：`[100%] Linking C executable zephyr/zephyr.elf`，无 pinctrl 冲突错误。

- [ ] **Step 1.9：提交**

```bash
git add firmware/boards/arm/23ab_nrf52840/23ab_nrf52840.dts firmware/src/board/board_config.c firmware/prj.conf
git commit -m "hw: fix DTS pin assignments to match CB23 schematic"
```

---

## Task 2：实现 BMI270 真实 I2C 驱动

**目标**：填充 `drv_bmi270.c` 的真实路径（chip ID 验证、陀螺仪读取、双击检测），fake 分支保持不变。

**Files:**
- Modify: `firmware/src/drivers/drv_bmi270.c`

- [ ] **Step 2.1：添加 Zephyr I2C 头文件和设备绑定**

在 `drv_bmi270.c` 顶部 `#include` 区域（`#else` 真实路径下），添加：
```c
#include <zephyr/drivers/i2c.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

/* I2C 设备绑定：通过 DTS nodelabel "imu" 获取挂载的 I2C 总线 */
static const struct device *i2c_dev;
#define BMI270_ADDR  DT_REG_ADDR(DT_NODELABEL(imu))  /* 0x68 */
```
- [ ] **Step 2.2：实现 `imu_init()` 真实路径**

替换 `drv_bmi270.c` 中 `imu_init()` 的 `#else` 分支（`/* TODO: Real I2C initialization */` 块）：
```c
    /* 获取 I2C 总线设备 */
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(imu)));
    if (!device_is_ready(i2c_dev)) {
        return false;
    }

    /* 验证芯片 ID */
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
```

- [ ] **Step 2.3：修正陀螺仪寄存器地址定义，实现 `imu_read_gyro()` 真实路径**

> **重要**：`drv_bmi270.c` 现有代码中 `BMI270_GYRO_X_LSB` 定义为 `0x12`，但 BMI270 datasheet 陀螺仪数据寄存器起始地址为 `0x0C`（`DATA_8`）。必须先修正宏定义，再使用它。

先修正寄存器地址宏（在文件顶部定义区）：
```c
/* 修正：BMI270 陀螺仪数据起始寄存器为 0x0C（DATA_8），非 0x12 */
#define BMI270_GYRO_X_LSB   0x0C
#define BMI270_GYRO_X_MSB   0x0D
#define BMI270_GYRO_Y_LSB   0x0E
#define BMI270_GYRO_Y_MSB   0x0F
#define BMI270_GYRO_Z_LSB   0x10
#define BMI270_GYRO_Z_MSB   0x11
```

然后替换 `imu_read_gyro()` 的 `#else` 分支：
```c
    uint8_t buf[6];
    /* 连续读陀螺仪 X/Y/Z 各 2 字节（小端序），起始地址 0x0C */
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
```

- [ ] **Step 2.4：实现 `imu_is_double_tap()` 真实路径**

替换 `imu_is_double_tap()` 的 `#else` 分支：
```c
    uint8_t status = 0;
    /* 读 INT_STATUS_1（0x1D），检查 D_TAP bit（bit 2）*/
    if (i2c_reg_read_byte(i2c_dev, BMI270_ADDR, 0x1D, &status) != 0) {
        return false;
    }
    return (status & BIT(2)) != 0;  /* BMI270 中断读后自动清 */
```

- [ ] **Step 2.5：验证 fake 模式单元测试仍通过**

```bash
cd firmware/tests/unit && west build -t run 2>&1 | tail -20
```
预期：所有测试 PASS，fake 驱动行为不变。

- [ ] **Step 2.6：验证真实模式可编译**

```bash
cd firmware && west build -b 23ab_nrf52840 2>&1 | tail -10
```
预期：编译成功，无 `i2c_dev` 未定义错误。

- [ ] **Step 2.7：提交**

```bash
git add firmware/src/drivers/drv_bmi270.c
git commit -m "driver: implement BMI270 real I2C init, gyro read, double-tap detect"
```

---

## Task 3：实现 PDM 真实驱动

**目标**：填充 `drv_pdm_mic.c` 的真实 Zephyr DMIC API 路径，fake 分支保持不变。

**Files:**
- Modify: `firmware/src/drivers/drv_pdm_mic.c`

- [ ] **Step 3.1：添加 DMIC 头文件和内存 Slab**

在 `drv_pdm_mic.c` 文件顶部添加（在 `#ifndef CONFIG_PDM_MIC_FAKE_MODE` 的真实路径区域）：
```c
#include <zephyr/drivers/audio/dmic.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

/* 内存 Slab：2 个缓冲块，每块 800 字节（400 samples × 2 bytes），4 字节对齐 */
K_MEM_SLAB_DEFINE(mic_slab, 800, 2, 4);

static const struct device *dmic_dev;
```

- [ ] **Step 3.2：实现 `mic_init()` 真实路径**

替换 `mic_init()` 的 `#else` 路径中的 `/* TODO */` 块：
```c
    dmic_dev = DEVICE_DT_GET(DT_NODELABEL(dmic0));
    if (!device_is_ready(dmic_dev)) {
        LOG_ERR("DMIC device not ready");
        return false;
    }
    mic_state.initialized = true;
    LOG_INF("Microphone initialized (real DMIC)");
    return true;
```

- [ ] **Step 3.3：实现 `mic_start()` 真实路径**

```c
    /* stream 必须先于 cfg 声明 */
    struct pcm_stream_cfg stream = {
        .pcm_rate   = MIC_SAMPLE_RATE_HZ,     /* 8000 */
        .pcm_width  = MIC_BITS_PER_SAMPLE,    /* 16 */
        .block_size = MIC_SAMPLES_PER_FRAME * 2, /* 800 bytes */
        .mem_slab   = &mic_slab,
    };
    struct dmic_cfg cfg = {
        .io      = { .pdm_clk_freq = 1000000U },
        .streams = &stream,
        .channel = { .req_num_streams = 1 },
    };
    if (dmic_configure(dmic_dev, &cfg) != 0) {
        LOG_ERR("DMIC configure failed");
        return;
    }
    if (dmic_trigger(dmic_dev, DMIC_TRIGGER_START) != 0) {
        LOG_ERR("DMIC start failed");
        return;
    }
    mic_state.running = true;
```

- [ ] **Step 3.4：实现 `mic_stop()` 真实路径**

```c
    dmic_trigger(dmic_dev, DMIC_TRIGGER_STOP);
    mic_state.running = false;
    mic_state.frame_ready = false;
```

- [ ] **Step 3.5：实现帧读取（定时器回调中调用 `dmic_read()`）**

新增真实模式下的定时器回调（在 `#else` 区域，与 fake timer 对称）：
```c
static void mic_real_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);
    if (!mic_state.running || mic_state.frame_ready) {
        return;
    }
    void *buf = NULL;
    uint32_t size = 0;
    if (dmic_read(dmic_dev, 0, &buf, &size, K_NO_WAIT) == 0 && buf != NULL) {
        memcpy(mic_state.buffers[mic_state.write_idx], buf, MIN(size, MIC_SAMPLES_PER_FRAME * 2));
        k_mem_slab_free(&mic_slab, &buf);
        mic_state.frame_ready = true;
        mic_state.write_idx = (mic_state.write_idx + 1) % MIC_NUM_BUFFERS;
    }
}
K_TIMER_DEFINE(mic_real_timer, mic_real_timer_handler, NULL);
```
在 `mic_start()` 真实路径末尾启动定时器：
```c
    k_timer_start(&mic_real_timer, K_MSEC(50), K_MSEC(50));
```
在 `mic_stop()` 真实路径末尾停止：
```c
    k_timer_stop(&mic_real_timer);
```

- [ ] **Step 3.6：验证 fake 模式单元测试仍通过**

```bash
cd firmware/tests/unit && west build -t run 2>&1 | tail -20
```
预期：PASS。

- [ ] **Step 3.7：验证真实模式可编译**

```bash
cd firmware && west build -b 23ab_nrf52840 2>&1 | tail -10
```
预期：编译成功，无 DMIC 符号未定义错误。

- [ ] **Step 3.8：提交**

```bash
git add firmware/src/drivers/drv_pdm_mic.c
git commit -m "driver: implement PDM mic real DMIC API path"
```
---

## Task 4：新建电量计骨架驱动

**目标**：创建 `drv_fuel_gauge.h/.c`，提供稳定接口，骨架实现返回固定值，型号确认后替换。

**Files:**
- Create: `firmware/src/drivers/drv_fuel_gauge.h`
- Create: `firmware/src/drivers/drv_fuel_gauge.c`
- Modify: `firmware/CMakeLists.txt`

- [ ] **Step 4.1：创建 `drv_fuel_gauge.h`**

```c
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
```

- [ ] **Step 4.2：创建 `drv_fuel_gauge.c`（骨架实现）**

```c
/*
 * SPDX-License-Identifier: Apache-2.0
 * CB23 Fuel Gauge Driver — Skeleton Implementation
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
```

- [ ] **Step 4.3：注册到 CMakeLists.txt**

在 `firmware/CMakeLists.txt` 的 `target_sources(app PRIVATE` 块中添加：
```cmake
    src/drivers/drv_fuel_gauge.c
```

- [ ] **Step 4.4：验证编译**

```bash
cd firmware && west build -b 23ab_nrf52840 -- -DCONFIG_BMI270_FAKE=y -DCONFIG_PDM_MIC_FAKE_MODE=y 2>&1 | tail -10
```
预期：编译成功，`drv_fuel_gauge.c` 被纳入。

- [ ] **Step 4.5：提交**

```bash
git add firmware/src/drivers/drv_fuel_gauge.h firmware/src/drivers/drv_fuel_gauge.c firmware/CMakeLists.txt
git commit -m "driver: add fuel gauge skeleton driver (MAX17048, I2C1)"
```

---

## Task 5：自检集成与端到端验证

**目标**：将电量计加入上电自检，验证整体编译和 fake 模式单元测试全部通过。

**Files:**
- Modify: `firmware/src/app/board_self_test.c`

- [ ] **Step 5.1：在 board_self_test.c 中添加电量计自检**

读取 `firmware/src/app/board_self_test.c`，在现有自检项之后添加：
```c
/* include 路径相对于 board_self_test.c 所在目录 src/app/，
   引用同级 drivers/ 目录使用 "../drivers/" 前缀 */
#include "../drivers/drv_fuel_gauge.h"

/* 在 board_self_test_run() 函数中添加 */
bool fuel_ok = fuel_gauge_init();
if (!fuel_ok) {
    log_warn("[SELF-TEST] Fuel gauge not detected (check I2C1 P0.20/P0.21)");
    /* 不将 fuel gauge 失败算作致命错误，硬件型号待确认 */
}
```

> **注意**：Zephyr 构建系统中 include 路径通常通过 CMakeLists.txt 的 `target_include_directories` 配置；如果项目已配置 `src/` 为 include 根目录，可改用 `"drivers/drv_fuel_gauge.h"`。检查现有驱动的 include 方式（如 `drv_log.h`），与之保持一致。

- [ ] **Step 5.2：运行全部 fake 模式单元测试**

```bash
cd firmware/tests/unit && west build -t run 2>&1
```
预期：`PROJECT EXECUTION SUCCESSFUL`，所有测试 PASS。

- [ ] **Step 5.3：验证真实模式完整编译**

```bash
cd firmware && west build -b 23ab_nrf52840 2>&1 | tail -5
```
预期：`[100%] Linking C executable zephyr/zephyr.elf`。

- [ ] **Step 5.4：提交**

```bash
git add firmware/src/app/board_self_test.c
git commit -m "app: add fuel gauge to board self-test"
```

---

## 验收检查清单

以下条目全部通过后本计划完成：

**DTS 引脚（Task 1）**
- [ ] `west build` 无 pinctrl 冲突警告
- [ ] LED 引脚为 P0.28/P0.29/P0.30（`gpio0 28/29/30`）
- [ ] IMU I2C0 为 P1.08/P1.09（`TWIM_SDA 1,8 / TWIM_SCL 1,9`）
- [ ] PDM 为 P0.24/P1.00（`PDM_CLK 0,24 / PDM_DIN 1,0`）
- [ ] SPI1 节点已删除

**BMI270 驱动（Task 2）**
- [ ] `imu_init()` 真实路径读 CHIP_ID 并校验
- [ ] `imu_read_gyro()` 真实路径用 `i2c_burst_read` 读 6 字节
- [ ] `imu_is_double_tap()` 读 INT_STATUS_1 bit 2
- [ ] fake 模式单元测试全部 PASS

**PDM 驱动（Task 3）**
- [ ] `mic_init()` 真实路径获取 DMIC 设备
- [ ] `mic_start()` 调用 `dmic_configure` + `dmic_trigger(START)`
- [ ] 50ms 定时器触发 `dmic_read()` 写入双缓冲
- [ ] fake 模式单元测试全部 PASS

**电量计（Task 4）**
- [ ] `drv_fuel_gauge.h/.c` 存在且接口完整（4个函数均有声明和实现）
- [ ] `CMakeLists.txt` 已注册 `drv_fuel_gauge.c`
- [ ] 骨架 `fuel_gauge_init()` 编译通过
- [ ] `fuel_gauge_get_soc()` 返回值在 0-100 范围内（骨架返回 100）
- [ ] `fuel_gauge_clear_alert()` 编译无错误

**自检集成（Task 5）**
- [ ] `board_self_test.c` 包含电量计自检项
- [ ] 所有单元测试 PASS（fake 模式）
- [ ] 真实模式完整编译成功



