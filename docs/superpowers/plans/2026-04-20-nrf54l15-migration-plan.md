# nRF54L15 硬件迁移实施计划

> **For agentic workers:** REQUIRED: Use superpowers:subagent-driven-development (if subagents available) or superpowers:executing-plans to implement this plan. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将 CB23 固件从 nRF52840 迁移到 nRF54L15 平台，完成 BSP 搭建和驱动骨架实现

**Architecture:** 分两阶段实施 - 阶段1在 fake mode 下完成平台搭建和驱动骨架（本计划），阶段2在真实硬件上验证。采用 TDD 方法，保持上层服务接口不变，仅修改驱动层和板级配置。

**Tech Stack:** nRF Connect SDK v2.6.0+, Zephyr RTOS 3.5+, nRF54L15 SoC, BMI1720 IMU, LP6248 电量计, WS2812 LED

---

## 文件结构规划

### 新建文件

**板级支持包 (BSP):**
- `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.dts` - 设备树配置
- `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_defconfig` - 默认 Kconfig
- `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.yaml` - 板级元数据
- `firmware/boards/arm/cb23_nrf54l15/Kconfig.board` - 板级 Kconfig
- `firmware/boards/arm/cb23_nrf54l15/Kconfig.defconfig` - 默认 Kconfig 值
- `firmware/boards/arm/cb23_nrf54l15/board.cmake` - CMake 配置

**驱动文件:**
- `firmware/src/drivers/drv_bmi1720.c` - BMI1720 驱动实现
- `firmware/src/drivers/drv_bmi1720.h` - BMI1720 驱动接口
- `firmware/src/drivers/drv_led_strip.c` - 单总线 LED 驱动
- `firmware/src/drivers/drv_led_strip.h` - 单总线 LED 接口

### 修改文件

- `firmware/src/drivers/drv_fuel_gauge.c` - 更新为 LP6248 实现
- `firmware/src/drivers/drv_fuel_gauge.h` - 更新接口定义
- `firmware/src/drivers/drv_pdm_mic.c` - 更新引脚配置
- `firmware/src/board/board_config.c` - 更新引脚映射
- `firmware/CMakeLists.txt` - 添加新驱动文件
- `firmware/prj.conf` - 更新配置选项
- `firmware/Kconfig` - 添加 fake mode 配置

### 删除文件

- `firmware/src/drivers/drv_bmi270.c` - 替换为 drv_bmi1720.c
- `firmware/src/drivers/drv_bmi270.h` - 替换为 drv_bmi1720.h
- `firmware/src/drivers/drv_led_pwm.c` - 替换为 drv_led_strip.c
- `firmware/src/drivers/drv_led_pwm.h` - 替换为 drv_led_strip.h

---

## Task 1: 创建 nRF54L15 板级支持包 (BSP)

**Files:**
- Create: `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.yaml`
- Create: `firmware/boards/arm/cb23_nrf54l15/Kconfig.board`
- Create: `firmware/boards/arm/cb23_nrf54l15/Kconfig.defconfig`
- Create: `firmware/boards/arm/cb23_nrf54l15/board.cmake`

- [ ] **Step 1: 创建板级元数据文件**

创建 `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.yaml`:

```yaml
identifier: cb23_nrf54l15
name: CB23 nRF54L15 Board
type: mcu
arch: arm
toolchain:
  - zephyr
  - gnuarmemb
supported:
  - adc
  - gpio
  - i2c
  - pdm
  - pwm
  - spi
  - uart
  - usb
```

- [ ] **Step 2: 创建 Kconfig.board**

创建 `firmware/boards/arm/cb23_nrf54l15/Kconfig.board`:

```kconfig
config BOARD_CB23_NRF54L15
	bool "CB23 nRF54L15 Board"
	depends on SOC_NRF54L15_CPUAPP
```

- [ ] **Step 3: 创建 Kconfig.defconfig**

创建 `firmware/boards/arm/cb23_nrf54l15/Kconfig.defconfig`:

```kconfig
if BOARD_CB23_NRF54L15

config BOARD
	default "cb23_nrf54l15"

endif # BOARD_CB23_NRF54L15
```

- [ ] **Step 4: 创建 board.cmake**

创建 `firmware/boards/arm/cb23_nrf54l15/board.cmake`:

```cmake
board_runner_args(jlink "--device=nRF54L15_xxAA" "--speed=4000")
include(${ZEPHYR_BASE}/boards/common/jlink.board.cmake)
```

- [ ] **Step 5: 验证目录结构**

运行: `ls -la firmware/boards/arm/cb23_nrf54l15/`

预期输出: 显示 4 个新建文件

- [ ] **Step 6: 提交 BSP 基础文件**

```bash
git add firmware/boards/arm/cb23_nrf54l15/
git commit -m "feat(bsp): add nRF54L15 board support package skeleton"
```

---

## Task 2: 创建设备树 (DTS) 配置

**Files:**
- Create: `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.dts`

- [ ] **Step 1: 创建 DTS 文件头部和基础结构**

创建 `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.dts`:

```dts
/dts-v1/;
#include <nordic/nrf54l15_cpuapp.dtsi>

/ {
    model = "CB23 nRF54L15 Board";
    compatible = "cb23,nrf54l15";

    chosen {
        zephyr,console = &uart0;
        zephyr,shell-uart = &uart0;
        zephyr,sram = &sram0;
        zephyr,flash = &flash0;
        zephyr,code-partition = &slot0_partition;
    };

    aliases {
        led-strip = &led_strip;
    };
};
```

- [ ] **Step 2: 添加 UART 配置**

在 DTS 文件末尾添加:

```dts
&uart0 {
    compatible = "nordic,nrf-uarte";
    status = "okay";
    current-speed = <115200>;
    pinctrl-0 = <&uart0_default>;
    pinctrl-1 = <&uart0_sleep>;
    pinctrl-names = "default", "sleep";
};
```

- [ ] **Step 3: 添加 Flash 分区配置**

继续添加:

```dts
&flash0 {
    partitions {
        compatible = "fixed-partitions";
        #address-cells = <1>;
        #size-cells = <1>;

        boot_partition: partition@0 {
            label = "mcuboot";
            reg = <0x0 0x10000>;
        };
        slot0_partition: partition@10000 {
            label = "image-0";
            reg = <0x10000 0x40000>;
        };
        slot1_partition: partition@50000 {
            label = "image-1";
            reg = <0x50000 0x40000>;
        };
        storage_partition: partition@90000 {
            label = "storage";
            reg = <0x90000 0x8000>;
        };
    };
};
```

- [ ] **Step 4: 添加 I2C0 配置 (IMU)**

继续添加:

```dts
&i2c0 {
    compatible = "nordic,nrf-twim";
    status = "okay";
    pinctrl-0 = <&i2c0_default>;
    pinctrl-1 = <&i2c0_sleep>;
    pinctrl-names = "default", "sleep";
    clock-frequency = <I2C_BITRATE_FAST>;

    imu: bmi1720@68 {
        compatible = "bosch,bmi1720";
        reg = <0x68>;
    };
};
```

- [ ] **Step 5: 添加 I2C1 配置 (电量计)**

继续添加:

```dts
&i2c1 {
    compatible = "nordic,nrf-twim";
    status = "okay";
    pinctrl-0 = <&i2c1_default>;
    pinctrl-1 = <&i2c1_sleep>;
    pinctrl-names = "default", "sleep";
    clock-frequency = <I2C_BITRATE_FAST>;

    fuel_gauge: lp6248@36 {
        compatible = "lowpower,lp6248";
        reg = <0x36>;
    };
};
```

---

- [ ] **Step 6: 添加 PDM 配置 (麦克风)**

继续添加:

```dts
&pdm0 {
    status = "okay";
    pinctrl-0 = <&pdm0_default>;
    pinctrl-1 = <&pdm0_sleep>;
    pinctrl-names = "default", "sleep";
    clock-source = "PCLK32M";
};
```

- [ ] **Step 7: 添加 SPI 和 LED Strip 配置**

在 DTS 根节点内添加:

```dts
    led_strip: ws2812 {
        compatible = "worldsemi,ws2812-spi";
        spi-max-frequency = <4000000>;
        spi-one-frame = <0x70>;
        spi-zero-frame = <0x40>;
        chain-length = <3>;
        color-mapping = <LED_COLOR_ID_RED
                         LED_COLOR_ID_GREEN
                         LED_COLOR_ID_BLUE>;
        reset-delay = <280>;
    };
```

然后添加 SPI 配置:

```dts
&spi0 {
    compatible = "nordic,nrf-spim";
    status = "okay";
    pinctrl-0 = <&spi0_default>;
    pinctrl-names = "default";
};
```

- [ ] **Step 8: 添加 pinctrl 配置**

在文件末尾添加完整的 pinctrl 配置:

```dts
&pinctrl {
    uart0_default: uart0_default {
        group1 {
            psels = <NRF_PSEL(UART_TX, 1, 11)>,
                    <NRF_PSEL(UART_RX, 1, 12)>;
        };
    };

    uart0_sleep: uart0_sleep {
        group1 {
            psels = <NRF_PSEL(UART_TX, 1, 11)>,
                    <NRF_PSEL(UART_RX, 1, 12)>;
            low-power-enable;
        };
    };

    i2c0_default: i2c0_default {
        group1 {
            psels = <NRF_PSEL(TWIM_SDA, 2, 5)>,
                    <NRF_PSEL(TWIM_SCL, 2, 1)>;
        };
    };

    i2c0_sleep: i2c0_sleep {
        group1 {
            psels = <NRF_PSEL(TWIM_SDA, 2, 5)>,
                    <NRF_PSEL(TWIM_SCL, 2, 1)>;
            low-power-enable;
        };
    };

    i2c1_default: i2c1_default {
        group1 {
            psels = <NRF_PSEL(TWIM_SDA, 1, 7)>,
                    <NRF_PSEL(TWIM_SCL, 1, 8)>;
        };
    };

    i2c1_sleep: i2c1_sleep {
        group1 {
            psels = <NRF_PSEL(TWIM_SDA, 1, 7)>,
                    <NRF_PSEL(TWIM_SCL, 1, 8)>;
            low-power-enable;
        };
    };

    pdm0_default: pdm0_default {
        group1 {
            psels = <NRF_PSEL(PDM_CLK, 1, 6)>,
                    <NRF_PSEL(PDM_DIN, 2, 10)>;
        };
    };

    pdm0_sleep: pdm0_sleep {
        group1 {
            psels = <NRF_PSEL(PDM_CLK, 1, 6)>,
                    <NRF_PSEL(PDM_DIN, 2, 10)>;
            low-power-enable;
        };
    };

    spi0_default: spi0_default {
        group1 {
            psels = <NRF_PSEL(SPIM_MOSI, 0, 4)>;
        };
    };
};
```

- [ ] **Step 9: 添加必要的 include 语句**

在 DTS 文件头部添加:

```dts
#include <dt-bindings/led/led.h>
```

- [ ] **Step 9: 添加必要的 include 语句**

在 DTS 文件头部添加:

```dts
#include <dt-bindings/led/led.h>
```

- [ ] **Step 10: 验证 DTS 语法**

运行: `west build -b cb23_nrf54l15 firmware -p --cmake-only`

预期: CMake 配置成功，DTS 解析无错误

- [ ] **Step 11: 提交 DTS 配置**

```bash
git add firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.dts
git commit -m "feat(bsp): add nRF54L15 device tree configuration"
```

---

## Task 3: 创建板级默认配置

**Files:**
- Create: `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_defconfig`

- [ ] **Step 1: 创建 defconfig 文件**

创建 `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_defconfig`:

```kconfig
# Board Configuration
CONFIG_SOC_SERIES_NRF54LX=y
CONFIG_SOC_NRF54L15_CPUAPP=y
CONFIG_BOARD_CB23_NRF54L15=y

# Console
CONFIG_CONSOLE=y
CONFIG_UART_CONSOLE=y
CONFIG_SERIAL=y

# GPIO
CONFIG_GPIO=y

# I2C
CONFIG_I2C=y

# SPI
CONFIG_SPI=y

# PDM
CONFIG_AUDIO_DMIC=y

# Flash
CONFIG_FLASH=y
CONFIG_FLASH_MAP=y

# Bluetooth
CONFIG_BT=y
CONFIG_BT_PERIPHERAL=y
CONFIG_BT_DEVICE_NAME="CB23"
```

- [ ] **Step 2: 验证配置加载**

运行: `west build -b cb23_nrf54l15 firmware -p`

预期: 板级配置加载成功（可能因缺少应用代码失败）

- [ ] **Step 3: 提交 defconfig**

```bash
git add firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_defconfig
git commit -m "feat(bsp): add nRF54L15 default configuration"
```

---

## Task 4: 实现 BMI1720 驱动骨架

**Files:**
- Create: `firmware/src/drivers/drv_bmi1720.h`
- Create: `firmware/src/drivers/drv_bmi1720.c`
- Delete: `firmware/src/drivers/drv_bmi270.h`
- Delete: `firmware/src/drivers/drv_bmi270.c`

- [ ] **Step 1: 创建 BMI1720 驱动头文件**

创建 `firmware/src/drivers/drv_bmi1720.h` (接口与 BMI270 保持一致):

```c
#ifndef DRV_BMI1720_H
#define DRV_BMI1720_H

#include <stdbool.h>
#include <stdint.h>

bool imu_init(void);
bool imu_read_chip_id(uint8_t *chip_id);
bool imu_read_gyro(float *gx, float *gy, float *gz);
bool imu_is_double_tap(void);

#ifdef CONFIG_BMI1720_FAKE
void fake_imu_set_gyro(float gx, float gy, float gz);
void fake_imu_set_gyro_z(float gz);
void fake_imu_set_double_tap(bool tap);
void fake_imu_reset(void);
#endif

#endif /* DRV_BMI1720_H */
```

- [ ] **Step 2: 创建 BMI1720 驱动实现（fake mode）**

创建 `firmware/src/drivers/drv_bmi1720.c`（完整代码见设计文档第6.1节），关键部分：

```c
#include "drv_bmi1720.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

/* BMI1720 寄存器定义 */
#define BMI1720_REG_CHIP_ID       0x00
#define BMI1720_REG_GYR_DATA_X    0x0C
#define BMI1720_REG_INT_STATUS    0x1D
#define BMI1720_REG_GYR_CONF      0x42

#define BMI1720_CHIP_ID_VALUE     0x1B
#define BMI1720_I2C_ADDR          0x68
#define GYRO_SENSITIVITY          16.4f

static const struct device *i2c_dev;
static bool initialized = false;

#ifdef CONFIG_BMI1720_FAKE
static float fake_gyro_x = 0.0f;
static float fake_gyro_y = 0.0f;
static float fake_gyro_z = 0.0f;
static bool fake_double_tap = false;

void fake_imu_set_gyro(float gx, float gy, float gz) {
    fake_gyro_x = gx; fake_gyro_y = gy; fake_gyro_z = gz;
}
void fake_imu_set_gyro_z(float gz) { fake_gyro_z = gz; }
void fake_imu_set_double_tap(bool tap) { fake_double_tap = tap; }
void fake_imu_reset(void) {
    fake_gyro_x = fake_gyro_y = fake_gyro_z = 0.0f;
    fake_double_tap = false;
}
#endif

bool imu_init(void) {
#ifdef CONFIG_BMI1720_FAKE
    initialized = true;
    fake_imu_reset();
    return true;
#else
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(imu)));
    if (!device_is_ready(i2c_dev)) return false;
    
    uint8_t chip_id = 0;
    if (i2c_reg_read_byte(i2c_dev, BMI1720_I2C_ADDR, 
                          BMI1720_REG_CHIP_ID, &chip_id) != 0) return false;
    if (chip_id != BMI1720_CHIP_ID_VALUE) return false;
    
    if (i2c_reg_write_byte(i2c_dev, BMI1720_I2C_ADDR, 
                           BMI1720_REG_GYR_CONF, 0xA9) != 0) return false;
    
    initialized = true;
    return true;
#endif
}

bool imu_read_gyro(float *gx, float *gy, float *gz) {
    if (!initialized || !gx || !gy || !gz) return false;
#ifdef CONFIG_BMI1720_FAKE
    *gx = fake_gyro_x; *gy = fake_gyro_y; *gz = fake_gyro_z;
    return true;
#else
    uint8_t buf[6];
    if (i2c_burst_read(i2c_dev, BMI1720_I2C_ADDR, 
                       BMI1720_REG_GYR_DATA_X, buf, 6) != 0) return false;
    
    int16_t raw_x = (int16_t)((buf[1] << 8) | buf[0]);
    int16_t raw_y = (int16_t)((buf[3] << 8) | buf[2]);
    int16_t raw_z = (int16_t)((buf[5] << 8) | buf[4]);
    
    *gx = (float)raw_x / GYRO_SENSITIVITY;
    *gy = (float)raw_y / GYRO_SENSITIVITY;
    *gz = (float)raw_z / GYRO_SENSITIVITY;
    return true;
#endif
}

bool imu_is_double_tap(void) {
    if (!initialized) return false;
#ifdef CONFIG_BMI1720_FAKE
    bool tap = fake_double_tap;
    fake_double_tap = false;
    return tap;
#else
    uint8_t status = 0;
    if (i2c_reg_read_byte(i2c_dev, BMI1720_I2C_ADDR, 
                          BMI1720_REG_INT_STATUS, &status) != 0) return false;
    return (status & BIT(2)) != 0;
#endif
}

bool imu_read_chip_id(uint8_t *chip_id) {
    if (!initialized || !chip_id) return false;
#ifdef CONFIG_BMI1720_FAKE
    *chip_id = BMI1720_CHIP_ID_VALUE;
    return true;
#else
    return i2c_reg_read_byte(i2c_dev, BMI1720_I2C_ADDR, 
                             BMI1720_REG_CHIP_ID, chip_id) == 0;
#endif
}
```

- [ ] **Step 3: 更新 motion_service 引用**

修改 `firmware/src/services/motion_service.c`:

```c
// 将 #include "drv_bmi270.h" 改为:
#include "drv_bmi1720.h"
```

- [ ] **Step 4: 删除旧驱动文件**

```bash
git rm firmware/src/drivers/drv_bmi270.h
git rm firmware/src/drivers/drv_bmi270.c
```

- [ ] **Step 5: 提交 BMI1720 驱动**

```bash
git add firmware/src/drivers/drv_bmi1720.h
git add firmware/src/drivers/drv_bmi1720.c
git add firmware/src/services/motion_service.c
git commit -m "feat(driver): replace BMI270 with BMI1720 driver"
```

---

## Task 5: 更新 LP6248 电量计驱动

**Files:**
- Modify: `firmware/src/drivers/drv_fuel_gauge.h`
- Modify: `firmware/src/drivers/drv_fuel_gauge.c`

- [ ] **Step 1: 更新驱动头文件**

修改 `firmware/src/drivers/drv_fuel_gauge.h`:

```c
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
```

- [ ] **Step 2: 更新驱动实现为 LP6248**

修改 `firmware/src/drivers/drv_fuel_gauge.c`，添加 LP6248 寄存器定义和实现：

```c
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

bool fuel_gauge_init(void) {
#ifdef CONFIG_FUEL_GAUGE_FAKE
    initialized = true;
    fake_soc = 100;
    return true;
#else
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(fuel_gauge)));
    if (!device_is_ready(i2c_dev)) return false;
    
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

uint8_t fuel_gauge_get_soc(void) {
    if (!initialized) return 0;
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

uint16_t fuel_gauge_get_voltage_mv(void) {
    if (!initialized) return 0;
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

bool fuel_gauge_is_charging(void) {
    return false;
}
```

- [ ] **Step 3: 运行单元测试（fake mode）**

运行: `west build -t run`

预期: 电量计相关测试通过

- [ ] **Step 4: 提交电量计驱动更新**

```bash
git add firmware/src/drivers/drv_fuel_gauge.h
git add firmware/src/drivers/drv_fuel_gauge.c
git commit -m "feat(driver): update fuel gauge driver for LP6248"
```

---

## Task 6: 实现单总线 LED 驱动

**Files:**
- Create: `firmware/src/drivers/drv_led_strip.h`
- Create: `firmware/src/drivers/drv_led_strip.c`
- Delete: `firmware/src/drivers/drv_led_pwm.h`
- Delete: `firmware/src/drivers/drv_led_pwm.c`
- Modify: `firmware/src/services/light_service.c`

- [ ] **Step 1: 创建 LED Strip 驱动头文件**

创建 `firmware/src/drivers/drv_led_strip.h`:

```c
#ifndef DRV_LED_STRIP_H
#define DRV_LED_STRIP_H

#include <stdbool.h>
#include <stdint.h>

bool led_strip_init(void);
void led_strip_set_color(uint8_t r, uint8_t g, uint8_t b);
void led_strip_off(void);
void led_strip_update(void);

#endif /* DRV_LED_STRIP_H */
```

- [ ] **Step 2: 创建 LED Strip 驱动实现**

创建 `firmware/src/drivers/drv_led_strip.c`:

```c
#include "drv_led_strip.h"
#include <zephyr/drivers/led_strip.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <string.h>

static const struct device *led_strip_dev;
static struct led_rgb pixels[3];

bool led_strip_init(void)
{
    led_strip_dev = DEVICE_DT_GET(DT_ALIAS(led_strip));
    if (!device_is_ready(led_strip_dev)) {
        return false;
    }

    memset(pixels, 0, sizeof(pixels));
    led_strip_update_rgb(led_strip_dev, pixels, 3);

    return true;
}

void led_strip_set_color(uint8_t r, uint8_t g, uint8_t b)
{
    pixels[0].r = r;
    pixels[0].g = g;
    pixels[0].b = b;
}

void led_strip_off(void)
{
    memset(pixels, 0, sizeof(pixels));
}

void led_strip_update(void)
{
    led_strip_update_rgb(led_strip_dev, pixels, 3);
}
```

- [ ] **Step 3: 更新 light_service 适配新 API**

修改 `firmware/src/services/light_service.c`，将 PWM API 调用替换为 LED Strip API

- [ ] **Step 4: 删除旧 LED PWM 驱动**

```bash
git rm firmware/src/drivers/drv_led_pwm.h
git rm firmware/src/drivers/drv_led_pwm.c
```

- [ ] **Step 5: 提交 LED Strip 驱动**

```bash
git add firmware/src/drivers/drv_led_strip.h
git add firmware/src/drivers/drv_led_strip.c
git add firmware/src/services/light_service.c
git commit -m "feat(driver): replace PWM LED with WS2812 LED strip driver"
```

---

## Task 7: 更新构建配置

**Files:**
- Modify: `firmware/CMakeLists.txt`
- Modify: `firmware/prj.conf`
- Modify: `firmware/Kconfig`

- [ ] **Step 1: 更新 CMakeLists.txt**

修改 `firmware/CMakeLists.txt`，更新驱动文件列表:

```cmake
target_sources(app PRIVATE
    src/drivers/drv_bmi1720.c      # 替换 drv_bmi270.c
    src/drivers/drv_fuel_gauge.c
    src/drivers/drv_pdm_mic.c
    src/drivers/drv_led_strip.c    # 替换 drv_led_pwm.c
    src/drivers/drv_log.c
    # ... 其他文件
)
```

- [ ] **Step 2: 更新 prj.conf**

修改 `firmware/prj.conf`，添加 LED Strip 和 fake mode 配置:

```kconfig
# LED Strip
CONFIG_LED_STRIP=y
CONFIG_WS2812_STRIP=y
CONFIG_WS2812_STRIP_SPI=y

# Fake Mode (for testing without hardware)
CONFIG_BMI1720_FAKE=y
CONFIG_FUEL_GAUGE_FAKE=y
CONFIG_PDM_MIC_FAKE_MODE=y
```

- [ ] **Step 3: 更新 Kconfig**

修改 `firmware/Kconfig`，添加 fake mode 选项:

```kconfig
config BMI1720_FAKE
    bool "Use fake BMI1720 driver for testing"
    default n
    help
      Enable fake mode for BMI1720 IMU driver

config FUEL_GAUGE_FAKE
    bool "Use fake fuel gauge driver for testing"
    default n
    help
      Enable fake mode for LP6248 fuel gauge driver
```

- [ ] **Step 4: 验证编译**

运行: `west build -b cb23_nrf54l15 firmware -p`

预期: 编译成功，无错误

- [ ] **Step 5: 提交构建配置**

```bash
git add firmware/CMakeLists.txt
git add firmware/prj.conf
git add firmware/Kconfig
git commit -m "build: update configuration for nRF54L15 platform"
```

---

## Task 8: 运行单元测试验证

**Files:**
- Test: `firmware/tests/unit/motion_service/src/test_motion_service.c`
- Test: `firmware/tests/unit/rms_service/src/test_rms_service.c`

- [ ] **Step 1: 配置 fake mode 并编译**

运行: `west build -b cb23_nrf54l15 firmware -p -- -DCONFIG_BMI1720_FAKE=y -DCONFIG_FUEL_GAUGE_FAKE=y`

预期: 编译成功，无错误

- [ ] **Step 2: 运行 motion_service 测试**

运行: 
```bash
cd firmware/tests/unit/motion_service
west build -b cb23_nrf54l15 -p
west build -t run
```

预期: 所有测试通过（fake mode）

- [ ] **Step 3: 运行 rms_service 测试**

运行:
```bash
cd firmware/tests/unit/rms_service
west build -b cb23_nrf54l15 -p
west build -t run
```

预期: 所有测试通过

- [ ] **Step 4: 验证主应用编译**

运行: `west build -b cb23_nrf54l15 firmware -p`

预期: 编译成功，生成 zephyr.elf

---

## Task 9: 更新文档和提交最终版本

**Files:**
- Modify: `README.md`
- Create: `docs/superpowers/plans/2026-04-20-nrf54l15-migration-completion.md`

- [ ] **Step 1: 更新 README**

修改 `README.md`，更新硬件平台信息:

```markdown
## 硬件平台

- **主控**: nRF54L15 (ARM Cortex-M33)
- **IMU**: BMI1720 (I2C)
- **电量计**: LP6248 (I2C)
- **麦克风**: MSM261 (PDM)
- **LED**: WS2812 单总线 RGB
```

- [ ] **Step 2: 创建完成报告**

创建 `docs/superpowers/plans/2026-04-20-nrf54l15-migration-completion.md`，记录:
- 完成的任务清单
- 验收标准检查结果
- 已知问题和待办事项

- [ ] **Step 3: 最终提交**

```bash
git add README.md
git add docs/superpowers/plans/2026-04-20-nrf54l15-migration-completion.md
git commit -m "docs: update documentation for nRF54L15 migration completion"
```

- [ ] **Step 4: 创建 Pull Request**

运行: `gh pr create --title "feat: nRF54L15 platform migration (Phase 1)" --body "完成 nRF54L15 平台搭建和驱动骨架实现"`

---

## 验收标准检查清单

### 阶段 1 验收（本计划范围）

- [ ] nRF54L15 BSP 创建完成，编译无错误
- [ ] 调试接口验证通过（SWD 连接、UART 日志输出）
- [ ] BMI1720 驱动骨架实现，fake mode 测试通过
- [ ] LP6248 驱动骨架实现，fake mode 测试通过
- [ ] 单总线 LED 驱动骨架实现
- [ ] 所有现有单元测试在 fake mode 下通过

### 后续阶段 2（真实硬件验证，不在本计划范围）

- BMI1720 初始化成功，读取芯片 ID = 0x1B
- BMI1720 陀螺仪数据读取正常，静止时 |gz| < 1°/s
- LP6248 初始化成功，读取电量百分比正常
- 单总线 LED 显示正常，RGB 三色可控
- PDM 麦克风录音正常，50ms/帧
- 完整状态机流程在真实硬件跑通

---

## 注意事项

1. **Fake Mode 优先**: 所有驱动先在 fake mode 下实现和测试，确保上层逻辑正确
2. **接口稳定性**: 驱动接口保持不变，上层服务（motion_service、light_service）零修改
3. **频繁提交**: 每完成一个独立功能立即提交，便于回滚和审查
4. **测试驱动**: 先写测试，再写实现，确保代码质量
5. **引脚待确认**: LED 引脚 P0.04 为暂定值，PCB 确认后需更新 DTS

---

**计划版本**: 1.0  
**创建日期**: 2026-04-20  
**预计工期**: 5-7 个工作日  
**依赖**: nRF Connect SDK v2.6.0+, Zephyr 3.5+
