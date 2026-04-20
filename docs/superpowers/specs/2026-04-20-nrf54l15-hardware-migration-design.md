# nRF54L15 硬件迁移设计文档

## 文档信息

- **日期**：2026-04-20
- **版本**：1.0
- **适用产品**：CB23 智能可穿戴设备（AI 智能灵珠）
- **分支**：`feature/23ab-firmware-cc-0420`
- **前置文档**：
  - `docs/superpowers/specs/2026-03-27-cb23-hardware-adaptation-design.md`
  - `docs/reference/51 - 设计 - 核心IC清单与引脚匹配V2.md`

---

## 1. 变更背景

硬件设计从 V1（nRF52840）升级到 V2（nRF54L15），涉及主控芯片更换、引脚全面重新分配、外设芯片变更等重大调整。

### 1.1 核心变更对比

| 维度 | V1 (nRF52840) | V2 (nRF54L15) | 影响等级 |
|------|--------------|--------------|---------|
| **主控芯片** | nRF52840 | nRF54L15 | 🔴 高 - 需平台迁移 |
| **IMU 芯片** | BMI270 | BMI1720 | 🟡 中 - 驱动重写 |
| **电量计** | MAX 系列 | LP6248 | 🟡 中 - 驱动重写 |
| **无线充电** | 未定型 | NU1680 | 🟢 低 - 固件无需处理 |
| **LED 驱动** | 3路 PWM (P0.28/29/30) | 单总线数字 LED (P0.xx) | 🔴 高 - 驱动方式改变 |
| **I2C 架构** | 1组共享总线 | 2组独立总线 | 🟡 中 - DTS 重构 |
| **中断机制** | IMU/电量计中断 | 全部取消，改轮询 | 🟢 低 - 简化逻辑 |

---

## 2. 迁移策略：分阶段验证

采用**方案 A（分阶段迁移）**，在 nRF54L15 平台上分两阶段完成：

### 阶段 1：平台搭建 + 驱动骨架（1周，硬件到位前）
- 创建 nRF54L15 板级支持包（BSP）
- 实现 BMI1720、LP6248 驱动骨架（fake mode）
- 验证编译通过、单元测试通过

### 阶段 2：真实硬件验证（1周，硬件到位后）
- 填充真实 I2C 通信路径
- 验证驱动初始化、数据读取
- 实现单总线 LED 驱动

---

## 3. 详细设计

### 3.1 nRF54L15 平台适配

#### 3.1.1 SDK 版本选择

**目标 SDK**：nRF Connect SDK v2.6.0+（支持 nRF54L15）

**关键依赖**：
- Zephyr RTOS 3.5+
- nRF54L15 SoC 支持包
- Bluetooth LE 5.4 协议栈

#### 3.1.2 板级配置文件创建

**新建目录结构**：
```
firmware/boards/arm/cb23_nrf54l15/
├── cb23_nrf54l15.dts          # 设备树
├── cb23_nrf54l15_defconfig    # 默认配置
├── cb23_nrf54l15.yaml         # 板级元数据
├── Kconfig.board              # Kconfig 配置
├── Kconfig.defconfig          # 默认 Kconfig
└── board.cmake                # CMake 配置
```

---

## 4. 引脚分配表（V2 最终版本）

### 4.1 主控引脚映射

| 功能模块 | 信号名 | nRF54L15 引脚 | 说明 |
|---------|--------|--------------|------|
| **NFC** | NFC1 | P1.02 | NFC 天线 1 |
|  | NFC2 | P1.03 | NFC 天线 2 |
| **LED** | LED_DIN | P0.04 (暂定) | 单总线数字 LED 数据线，待 PCB 确认 |
| **PDM 麦克风 (MSM261)** | MP_CLOCK | P1.06 | PDM 时钟输出（占用 AIN2） |
|  | MP_DATA | P2.10 | PDM 数据输入 |
| **IMU (BMI1720)** | SCL | P2.01 | I2C_0 时钟线 |
|  | SDA | P2.05 | I2C_0 数据线 |
|  | INT1 | NC | 未连接（改轮询） |
|  | INT2 | NC | 未连接（改轮询） |
| **电量计 (LP6248)** | MAX_SCL | P1.08 | I2C_1 时钟线 |
|  | MAX_SDA | P1.07 | I2C_1 数据线 |
|  | MAX_ALRT | NC | 未连接（改轮询） |
| **调试接口** | SWDIO | P0.18 | SWD 数据线（参考 nRF54L15DK） |
|  | SWDCLK | P0.19 | SWD 时钟线（参考 nRF54L15DK） |
|  | UART_TX | P1.11 | 串口发送（参考 nRF54L15DK） |
|  | UART_RX | P1.12 | 串口接收（参考 nRF54L15DK） |

**注意事项**：
- LED_DIN 引脚暂定 P0.04，PCB 确认后需同步更新 DTS
- 调试接口引脚参考 nRF54L15DK 开发板配置，实际 PCB 可能不同
- P1.06 (PDM_CLK) 占用 AIN2，不可再用于 ADC

---

## 5. 设备树（DTS）设计

### 5.1 顶层设备树结构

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

&uart0 {
    compatible = "nordic,nrf-uarte";
    status = "okay";
    current-speed = <115200>;
    pinctrl-0 = <&uart0_default>;
    pinctrl-1 = <&uart0_sleep>;
    pinctrl-names = "default", "sleep";
};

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
};
```

### 5.2 I2C 总线配置

#### I2C_0：IMU (BMI1720)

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

&pinctrl {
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
};
```

#### I2C_1：电量计 (LP6248)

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

&pinctrl {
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
};
```

### 5.3 PDM 麦克风配置

```dts
&pdm0 {
    status = "okay";
    pinctrl-0 = <&pdm0_default>;
    pinctrl-1 = <&pdm0_sleep>;
    pinctrl-names = "default", "sleep";
    clock-source = "PCLK32M";
};

&pinctrl {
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
};
```

### 5.4 单总线 LED 配置

```dts
/ {
    led_strip: ws2812 {
        compatible = "worldsemi,ws2812-spi";
        spi-max-frequency = <4000000>;
        spi-one-frame = <0x70>;
        spi-zero-frame = <0x40>;
        chain-length = <3>;  /* 3 颗 WS2812 LED（RGB 各 1 颗） */
        color-mapping = <LED_COLOR_ID_RED
                         LED_COLOR_ID_GREEN
                         LED_COLOR_ID_BLUE>;
        reset-delay = <280>;
    };
};

&spi0 {
    compatible = "nordic,nrf-spim";
    status = "okay";
    pinctrl-0 = <&spi0_default>;
    pinctrl-names = "default";
};

&pinctrl {
    spi0_default: spi0_default {
        group1 {
            psels = <NRF_PSEL(SPIM_MOSI, 0, 4)>;
        };
    };
};
```

---

## 6. 驱动实现设计

### 6.1 BMI1720 驱动

#### 6.1.1 寄存器定义

```c
/* BMI1720 关键寄存器地址 */
#define BMI1720_REG_CHIP_ID       0x00
#define BMI1720_REG_GYR_DATA_X    0x0C
#define BMI1720_REG_ACC_DATA_X    0x12
#define BMI1720_REG_INT_STATUS    0x1D
#define BMI1720_REG_GYR_CONF      0x42
#define BMI1720_REG_ACC_CONF      0x40

#define BMI1720_CHIP_ID_VALUE     0x1B  /* 来自 BMI1720 数据手册 */
#define BMI1720_I2C_ADDR          0x68  /* SDO=GND 配置 */
#define GYRO_SENSITIVITY          16.4f /* ±2000°/s 量程 */
```

#### 6.1.2 初始化流程

```c
bool imu_init(void)
{
#ifdef CONFIG_BMI1720_FAKE
    initialized = true;
    fake_imu_reset();
    return true;
#else
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(imu)));
    if (!device_is_ready(i2c_dev)) {
        return false;
    }

    uint8_t chip_id = 0;
    if (i2c_reg_read_byte(i2c_dev, BMI1720_ADDR, 
                          BMI1720_REG_CHIP_ID, &chip_id) != 0) {
        return false;
    }
    if (chip_id != BMI1720_CHIP_ID_VALUE) {
        return false;
    }

    if (i2c_reg_write_byte(i2c_dev, BMI1720_ADDR, 
                           BMI1720_REG_GYR_CONF, 0xA9) != 0) {
        return false;
    }

    if (i2c_reg_write_byte(i2c_dev, BMI1720_ADDR, 
                           BMI1720_REG_ACC_CONF, 0xA8) != 0) {
        return false;
    }

    initialized = true;
    return true;
#endif
}
```

#### 6.1.3 陀螺仪读取（轮询方式）

```c
bool imu_read_gyro(float *gx, float *gy, float *gz)
{
    if (!initialized || !gx || !gy || !gz) {
        return false;
    }

#ifdef CONFIG_BMI1720_FAKE
    *gx = fake_gyro_x;
    *gy = fake_gyro_y;
    *gz = fake_gyro_z;
    return true;
#else
    uint8_t buf[6];
    if (i2c_burst_read(i2c_dev, BMI1720_ADDR, 
                       BMI1720_REG_GYR_DATA_X, buf, 6) != 0) {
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
```

### 6.2 LP6248 电量计驱动

#### 6.2.1 寄存器定义

```c
/* LP6248 关键寄存器地址 */
#define LP6248_REG_VCELL         0x02
#define LP6248_REG_SOC           0x04
#define LP6248_REG_MODE          0x06
#define LP6248_REG_VERSION       0x08
#define LP6248_REG_CONFIG        0x0C
#define LP6248_REG_COMMAND       0xFE

#define LP6248_I2C_ADDR          0x36  /* 来自 LP6248 数据手册 */
```

#### 6.2.2 驱动接口定义

```c
/* drv_fuel_gauge.h */
bool fuel_gauge_init(void);
uint8_t fuel_gauge_get_soc(void);
uint16_t fuel_gauge_get_voltage_mv(void);
bool fuel_gauge_is_charging(void);
```

#### 6.2.3 初始化实现

```c
bool fuel_gauge_init(void)
{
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
```

---


#### 6.2.4 电量读取（轮询方式）

```c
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
```

### 6.3 单总线 LED 驱动

#### 6.3.1 驱动架构

使用 Zephyr LED Strip API，通过 SPI 模拟 WS2812 时序。

```c
/* drv_led_strip.h */
bool led_strip_init(void);
void led_strip_set_color(uint8_t r, uint8_t g, uint8_t b);
void led_strip_off(void);
void led_strip_update(void);
```

#### 6.3.2 初始化实现

```c
#include <zephyr/drivers/led_strip.h>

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
```

#### 6.3.3 颜色设置

```c
void led_strip_set_color(uint8_t r, uint8_t g, uint8_t b)
{
    pixels[0].r = r;
    pixels[0].g = g;
    pixels[0].b = b;
}

void led_strip_update(void)
{
    led_strip_update_rgb(led_strip_dev, pixels, 3);
}
```

---

## 7. 改动文件清单

### 7.1 新建文件

| 文件路径 | 说明 |
|---------|------|
| `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.dts` | nRF54L15 设备树 |
| `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_defconfig` | 默认配置 |
| `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15.yaml` | 板级元数据 |
| `firmware/boards/arm/cb23_nrf54l15/Kconfig.board` | Kconfig 配置 |
| `firmware/boards/arm/cb23_nrf54l15/Kconfig.defconfig` | 默认 Kconfig |
| `firmware/boards/arm/cb23_nrf54l15/board.cmake` | CMake 配置 |
| `firmware/src/drivers/drv_led_strip.c` | 单总线 LED 驱动实现 |
| `firmware/src/drivers/drv_led_strip.h` | 单总线 LED 驱动接口 |

### 7.2 修改文件

| 文件路径 | 改动说明 |
|---------|---------|
| `firmware/src/drivers/drv_bmi270.c` | 重命名为 `drv_bmi1720.c`，更新寄存器定义和芯片 ID |
| `firmware/src/drivers/drv_bmi270.h` | 重命名为 `drv_bmi1720.h`，接口保持不变 |
| `firmware/src/drivers/drv_fuel_gauge.c` | 更新为 LP6248 驱动实现 |
| `firmware/src/drivers/drv_fuel_gauge.h` | 更新接口定义 |
| `firmware/src/drivers/drv_pdm_mic.c` | 更新 PDM 引脚配置 |
| `firmware/src/services/light_service.c` | 适配单总线 LED API |
| `firmware/CMakeLists.txt` | 添加 `drv_led_strip.c` |
| `firmware/prj.conf` | 添加 LED Strip 配置 |
| `firmware/Kconfig` | 添加 BMI1720/LP6248 fake mode 配置 |

### 7.3 不改动文件（接口稳定）

- `motion_service.c/.h`
- `audio_service.c/.h`
- `rms_service.c/.h`
- `export_service.c/.h`
- `app_state_machine.c/.h`
- 所有单元测试文件

---

## 8. 验收标准

### 8.1 阶段 1 验收（平台搭建 + 驱动骨架）

- [ ] nRF54L15 BSP 创建完成，编译无错误
- [ ] 调试接口验证通过（SWD 连接、UART 日志输出）
- [ ] BMI1720 驱动骨架实现，fake mode 测试通过
- [ ] LP6248 驱动骨架实现，fake mode 测试通过
- [ ] 单总线 LED 驱动骨架实现
- [ ] 所有现有单元测试在 fake mode 下通过

### 8.2 阶段 2 验收（真实硬件验证）

- [ ] BMI1720 初始化成功，读取芯片 ID = 0x1B
- [ ] BMI1720 陀螺仪数据读取正常，静止时 |gz| < 1°/s
- [ ] LP6248 初始化成功，读取电量百分比正常
- [ ] 单总线 LED 显示正常，RGB 三色可控
- [ ] PDM 麦克风录音正常，50ms/帧
- [ ] 完整状态机流程在真实硬件跑通

---

## 9. 风险与缓解措施

| 风险 | 影响 | 缓解措施 |
|------|------|---------|
| nRF54L15 SDK 不稳定 | 🔴 高 | 使用 LTS 版本（v2.6.0+），提前验证关键 API |
| 调试接口引脚不匹配 | 🔴 高 | 参考 nRF54L15DK 配置，PCB 设计前与硬件确认 |
| BMI1720 数据手册不完整 | 🟡 中 | 参考 BMI270 寄存器映射，联系 Bosch 技术支持 |
| LP6248 I2C 地址冲突 | 🟡 中 | 使用独立 I2C 总线，硬件确认地址（数据手册 0x36） |
| 单总线 LED 引脚未定 | 🟡 中 | 暂用 P0.04，PCB 确认后更新 DTS，阶段 1 前完成 |
| 硬件延期到位 | 🟡 中 | 阶段 1 在 fake mode 下完成，硬件到位后快速验证 |
| 迁移失败需回滚 | 🟢 低 | 保留 nRF52840 分支，确保可快速回退到 V1 |

---

## 10. 时间规划

### 阶段 1：平台搭建 + 驱动骨架（1周）

| 任务 | 工作量 | 负责人 | 状态 |
|------|--------|--------|------|
| 创建 nRF54L15 BSP | 2天 | 固件工程师 | 待开始 |
| BMI1720 驱动骨架 | 1天 | 固件工程师 | 待开始 |
| LP6248 驱动骨架 | 1天 | 固件工程师 | 待开始 |
| 单总线 LED 驱动骨架 | 1天 | 固件工程师 | 待开始 |
| 编译验证 + 单元测试 | 1天 | 固件工程师 | 待开始 |

### 阶段 2：真实硬件验证（1周）

| 任务 | 工作量 | 负责人 | 状态 |
|------|--------|--------|------|
| BMI1720 真实 I2C 调试 | 2天 | 固件工程师 | 待硬件 |
| LP6248 真实 I2C 调试 | 1天 | 固件工程师 | 待硬件 |
| 单总线 LED 调试 | 1天 | 固件工程师 | 待硬件 |
| PDM 麦克风验证 | 1天 | 固件工程师 | 待硬件 |
| 端到端功能验证 | 1天 | 固件工程师 | 待硬件 |

---

## 11. 参考文档

- `docs/reference/51 - 设计 - 核心IC清单与引脚匹配V2.md` — V2 引脚分配
- `docs/superpowers/specs/2026-03-27-cb23-hardware-adaptation-design.md` — V1 硬件适配
- BMI1720 Datasheet — 寄存器地址与初始化序列
- LP6248 Datasheet — 电量计寄存器映射
- nRF54L15 Product Specification — 芯片规格与引脚定义
- nRF Connect SDK v2.6.0 Documentation — SDK 使用指南
- Zephyr LED Strip API — `zephyr/drivers/led_strip.h`

---

**文档版本**: 1.0  
**最后更新**: 2026-04-20  
**维护者**: CB23 固件团队
