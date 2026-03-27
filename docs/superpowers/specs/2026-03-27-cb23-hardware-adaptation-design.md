# CB23 硬件适配设计文档

## 文档信息

- **日期**：2026-03-27
- **版本**：1.0
- **适用产品**：CB23 智能可穿戴设备（AI 智能灵珠）
- **分支**：`feature/23ab-firmware-cc`
- **前置文档**：`docs/superpowers/specs/2026-03-17-23ab-device-firmware-mvp-design.md`

---

## 1. 问题背景

当前 MVP 固件实现（commit `e6396ca`）使用了占位引脚配置，与硬件 IC 清单文档（`docs/reference/37-设计-核心IC清单与引脚分配表.md`）及电路板原理图不一致。具体问题：

1. **DTS 引脚全部为占位值**：LED、IMU、PDM 引脚均与真实硬件不符
2. **SPI1 节点占用真实 LED 引脚**：DTS 中 SPI1 使用 P0.28/P0.29/P0.30，与硬件 LED 引脚冲突
3. **I2C0 引脚与 SWD 调试接口冲突**：当前 P0.26/P0.27 是 SWDCLK/SWDIO
4. **IMU compatible 字符串错误**：DTS 写的是 `invensense,icm42605`，实际芯片是 Bosch BMI270
5. **驱动均为存根**：`drv_bmi270.c` 和 `drv_pdm_mic.c` 的真实路径全是 `// TODO`
6. **电量计驱动缺失**：硬件有电量计（MAX 系列，I2C），固件无对应驱动

---

## 2. 硬件引脚真实值（来源：IC清单文档 + 原理图）

### 2.1 LED 引脚

| 信号 | MCU 引脚 | 说明 |
|------|---------|------|
| LED_R | P0.30 | 红色 LED |
| LED_G | P0.29 | 绿色 LED |
| LED_B | P0.28 | 蓝色 LED |

### 2.2 IMU（BMI270）引脚

| 信号 | MCU 引脚 | 说明 |
|------|---------|------|
| IMU_SDA | P1.08 | I2C 数据线（独立 I2C0 总线，不与电量计共享） |
| IMU_SCL | P1.09 | I2C 时钟线（独立 I2C0 总线，不与电量计共享） |
| INT_1 | P0.12 | 运动检测中断 |
| INT_2 | P0.13 | 高 G 加速度检测中断 |

> **注意**：参考文档 `37-设计-核心IC清单与引脚分配表.md` 第 2.2 节和 2.5 节均标注了"与对方共享"，但 IMU（P1.08/P1.09）和电量计（P0.20/P0.21）物理引脚地址不同，不可能共享同一 I2C 总线。该备注为原始文档笔误。本文档以真实引脚地址为准，采用双总线分离方案：IMU 走 I2C0，电量计走 I2C1。

### 2.3 麦克风（PDM）引脚

| 信号 | MCU 引脚 | 说明 |
|------|---------|------|
| MP_CLOCK | P0.24 | PDM 时钟信号 |
| MP_DATA | P1.00 | PDM 数据输入 |

### 2.4 电量计（MAX 系列）引脚

| 信号 | MCU 引脚 | 说明 |
|------|---------|------|
| MAX_SDA | P0.20 | I2C 数据线 |
| MAX_SCL | P0.21 | I2C 时钟线 |
| MAX_ALRT | P0.22 | 低电量告警中断 |

### 2.5 调试接口

| 信号 | MCU 引脚 | 说明 |
|------|---------|------|
| SWDIO | P0.25 | SWD 数据线 |
| SWDCLK | P0.26 | SWD 时钟线 |
| UART_TX | P0.06 | 串口发送 |
| UART_RX | P0.08 | 串口接收 |

---

## 3. 解决方案：分层硬件适配（方案 A）

采用自底向上的分层适配策略，保持上层服务（`motion_service`、`audio_service`、`app_state_machine`）不变，仅修改驱动层和板级配置。

### 3.1 适配原则

- 保持 `#ifdef CONFIG_BMI270_FAKE` 和 `#ifdef CONFIG_PDM_MIC_FAKE_MODE` 分支不变，测试可继续在 fake 模式下运行
- 驱动对外接口（`.h` 文件）不改变，上层服务零修改
- 电量计驱动先提供骨架接口，型号确认后填充实现
- 每层适配可独立验证，失败时排查范围明确

---

## 4. 详细设计

### 4.1 设备树修正（`23ab_nrf52840.dts`）

#### 4.1.1 删除 SPI1 节点

当前 SPI1 占用 P0.28/P0.29/P0.30（真实 LED 引脚），MVP 阶段不使用 SPI，直接删除该节点和对应 pinctrl。

#### 4.1.2 LED GPIO 修正

```dts
leds {
    compatible = "gpio-leds";
    led_r: led_0 {
        gpios = <&gpio0 30 GPIO_ACTIVE_LOW>;  /* P0.30 */
    };
    led_g: led_1 {
        gpios = <&gpio0 29 GPIO_ACTIVE_LOW>;  /* P0.29 */
    };
    led_b: led_2 {
        gpios = <&gpio0 28 GPIO_ACTIVE_LOW>;  /* P0.28 */
    };
};
```

#### 4.1.3 PWM pinctrl 修正

```dts
pwm0_default: pwm0_default {
    group1 {
        psels = <NRF_PSEL(PWM_OUT0, 0, 30)>,  /* LED_R */
                <NRF_PSEL(PWM_OUT1, 0, 29)>,  /* LED_G */
                <NRF_PSEL(PWM_OUT2, 0, 28)>;  /* LED_B */
    };
};
```

**PWM 通道与 LED 颜色映射表**（`drv_led_pwm.c` 中 DT alias 对应关系）：

| PWM 通道 | DT alias | LED 颜色 | GPIO 引脚 |
|---------|---------|---------|----------|
| PWM_OUT0 (ch0) | `pwm-led-r` | LED_R 红色 | P0.30 |
| PWM_OUT1 (ch1) | `pwm-led-g` | LED_G 绿色 | P0.29 |
| PWM_OUT2 (ch2) | `pwm-led-b` | LED_B 蓝色 | P0.28 |

`drv_led_pwm.c` 中 `PWM_DT_SPEC_GET_OR(DT_ALIAS(pwm_led_r), {0})` 等宏通过上述 alias 绑定通道，无需修改驱动代码逻辑，仅需更新 DTS pinctrl。

#### 4.1.4 I2C0 修正（IMU，P1.08/P1.09）

```dts
&i2c0 {
    /* IMU I2C: P1.08(SDA), P1.09(SCL) */
    status = "okay";
    pinctrl-0 = <&i2c0_default>;
    pinctrl-1 = <&i2c0_sleep>;
    pinctrl-names = "default", "sleep";
    clock-frequency = <I2C_BITRATE_FAST>;

    imu: bmi270@68 {
        compatible = "bosch,bmi270";  /* 修正 compatible */
        reg = <0x68>;
        int-gpios = <&gpio0 12 GPIO_ACTIVE_HIGH>;  /* INT1 = P0.12 */
    };
};

i2c0_default: i2c0_default {
    group1 {
        psels = <NRF_PSEL(TWIM_SDA, 1, 8)>,   /* P1.08 */
                <NRF_PSEL(TWIM_SCL, 1, 9)>;   /* P1.09 */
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

#### 4.1.5 新增 I2C1（电量计，P0.20/P0.21）

```dts
&i2c1 {
    compatible = "nordic,nrf-twi";
    status = "okay";
    clock-frequency = <I2C_BITRATE_FAST>;

    fuel_gauge: fuel_gauge@36 {
        /* 地址待硬件确认，MAX17048 为 0x36 */
        compatible = "maxim,max17048";
        reg = <0x36>;
        alert-gpios = <&gpio0 22 GPIO_ACTIVE_LOW>;  /* MAX_ALRT */
    };
};

i2c1_default: i2c1_default {
    group1 {
        psels = <NRF_PSEL(TWIM_SDA, 0, 20)>,  /* P0.20 */
                <NRF_PSEL(TWIM_SCL, 0, 21)>;  /* P0.21 */
    };
};
```

#### 4.1.6 PDM pinctrl 修正

```dts
pdm0_default: pdm0_default {
    group1 {
        psels = <NRF_PSEL(PDM_CLK, 0, 24)>,   /* P0.24 */
                <NRF_PSEL(PDM_DIN, 1, 0)>;    /* P1.00 */
    };
};
```

### 4.2 BMI270 真实 I2C 驱动实现（`drv_bmi270.c`）

#### 4.2.1 寄存器定义

```c
/* BMI270 寄存器地址 */
#define BMI270_REG_CHIP_ID       0x00  /* 芯片ID，期望值 0x24 */
#define BMI270_REG_GYR_DATA_X    0x0C  /* 陀螺仪 X 数据低字节（共6字节） */
#define BMI270_REG_INT_STATUS_1  0x1D  /* 中断状态寄存器 */
#define BMI270_REG_GYR_CONF      0x42  /* 陀螺仪配置 */
#define BMI270_REG_INT1_IO_CTRL  0x53  /* INT1 引脚输出配置 */
#define BMI270_REG_FEAT_PAGE     0x2F  /* 特征页选择 */

/* 中断状态 bit */
#define BMI270_INT_D_TAP         BIT(2)  /* 双击中断 bit */

/* 陀螺仪灵敏度：±2000°/s 量程 */
#define GYRO_SENSITIVITY         16.4f   /* LSB / (°/s) */
```

#### 4.2.2 `imu_init()` 真实实现逻辑

**设备绑定宏（在 `.c` 文件顶部定义）**：

```c
/* 通过 DTS nodelabel 获取 I2C 控制器设备 */
static const struct device *i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(imu)));
/* BMI270 I2C 地址（来自 DTS reg = <0x68>）*/
#define BMI270_ADDR  DT_REG_ADDR(DT_NODELABEL(imu))  /* 0x68 */
```

**初始化步骤**：

1. `device_is_ready(i2c_dev)` 检查总线就绪
2. `i2c_reg_read_byte(i2c_dev, BMI270_ADDR, BMI270_REG_CHIP_ID, &id)`，校验 `id == 0x24`，不符则返回 `false`
3. `i2c_reg_write_byte(i2c_dev, BMI270_ADDR, BMI270_REG_GYR_CONF, 0xA9)`：ODR 100Hz，±2000°/s
4. `i2c_reg_write_byte(i2c_dev, BMI270_ADDR, BMI270_REG_INT1_IO_CTRL, 0x0A)`：INT1 推挽输出，高电平有效
5. 通过 `BMI270_REG_FEAT_PAGE` 写入双击检测配置（阈值 / 时间窗口）

#### 4.2.3 `imu_read_gyro()` 真实实现逻辑

1. 连续读 6 字节：`GYR_DATA_X`(0x0C) ~ `GYR_DATA_Z+1`(0x11)
2. 组合：`int16_t raw = (int16_t)((buf[1] << 8) | buf[0])`
3. 转换：`*gz = (float)raw_z / GYRO_SENSITIVITY`

#### 4.2.4 `imu_is_double_tap()` 真实实现逻辑

1. 读 `INT_STATUS_1`（0x1D）
2. 检查 `D_TAP` bit（bit 2）
3. BMI270 中断状态寄存器读后自动清，无需额外清零操作

#### 4.2.5 接口保持不变

`drv_bmi270.h` 的公开接口不改变，上层 `motion_service.c` 零修改。

---

### 4.3 PDM 真实驱动实现（`drv_pdm_mic.c`）

#### 4.3.1 Zephyr DMIC API 调用序列

```c
/* mic_init() */
const struct device *dmic_dev = DEVICE_DT_GET(DT_NODELABEL(dmic0));
/* stream 必须先于 cfg 声明，因为 cfg.streams 引用 &stream */
struct pcm_stream_cfg stream = {
    .pcm_rate = 8000,         /* 8kHz 采样率 */
    .pcm_width = 16,          /* 16-bit */
    .block_size = 800,        /* 400 samples × 2 bytes */
    .mem_slab = &mic_slab,    /* Zephyr 内存 slab */
};
struct dmic_cfg cfg = {
    .io = { .pdm_clk_freq = 1000000U },  /* 1MHz PDM 时钟 */
    .streams = &stream,
    .channel = { .req_num_streams = 1 },
};
dmic_configure(dmic_dev, &cfg);
```

#### 4.3.2 双缓冲读取逻辑

- `mic_start()`：调用 `dmic_trigger(dev, DMIC_TRIGGER_START)`，启动 50ms 周期定时器触发 `dmic_read()`
- `dmic_read()` 获取 PCM 块后，写入 `mic_state.buffers[write_idx]`，设置 `frame_ready = true`
- `mic_stop()`：调用 `dmic_trigger(dev, DMIC_TRIGGER_STOP)`，停止定时器
- `mic_has_frame()` / `mic_get_frame()`：接口不变，内部数据来源从 fake 定时器换为 DMIC 回调

#### 4.3.3 内存 Slab 配置

```c
/* 2 个缓冲块，每块 800 字节（400 samples × 2），4 字节对齐 */
K_MEM_SLAB_DEFINE(mic_slab, 800, 2, 4);
```

---

### 4.4 电量计驱动骨架（`drv_fuel_gauge.c/.h`）

#### 4.4.1 接口定义（`drv_fuel_gauge.h`）

```c
bool fuel_gauge_init(void);         /* 初始化，校验芯片 ID */
uint8_t fuel_gauge_get_soc(void);   /* 返回电量百分比 0-100 */
bool fuel_gauge_get_alert(void);    /* 返回低电量告警状态 */
void fuel_gauge_clear_alert(void);  /* 清除告警标志 */
```

#### 4.4.2 实现说明

- 电量计型号待硬件确认（文档标注\"如MAX\"，可能为 MAX17048）；当前骨架预设地址 `0x36`，实际地址以硬件确认为准
- `fuel_gauge_init()`：读芯片版本寄存器做存活检查，失败时记录警告但不阻断启动
- `fuel_gauge_get_soc()`：读 SOC 寄存器（MAX17048 为 `0x04`），转换为百分比
- `fuel_gauge_get_alert()`：读 ALRT 引脚 GPIO 电平（P0.22）或读状态寄存器
- 骨架实现先返回固定值（SOC=100%，alert=false），型号确认后替换

---

## 5. 改动文件清单

| 文件 | 改动类型 | 改动说明 |
|------|---------|--------|
| `firmware/boards/arm/23ab_nrf52840/23ab_nrf52840.dts` | 修改 | 修正全部引脚，删除 SPI1，新增 I2C1 电量计节点 |
| `firmware/src/board/board_config.c` | 修改 | 更新注释 pinmap 与 DTS 保持一致 |
| `firmware/src/drivers/drv_bmi270.c` | 修改 | 填充真实 I2C 初始化、陀螺仪读取、双击检测逻辑 |
| `firmware/src/drivers/drv_pdm_mic.c` | 修改 | 填充真实 Zephyr DMIC API 路径 |
| `firmware/src/drivers/drv_fuel_gauge.c` | 新建 | 电量计驱动骨架实现 |
| `firmware/src/drivers/drv_fuel_gauge.h` | 新建 | 电量计驱动接口定义 |
| `firmware/CMakeLists.txt` | 修改 | 新增 `src/drivers/drv_fuel_gauge.c` 到 app target |
| `firmware/src/app/board_self_test.c` | 修改 | 新增电量计初始化自检项 |
| `firmware/prj.conf` | 修改 | 移除 `CONFIG_SPI`；电量计 Kconfig 符号以实际 Zephyr/NCS 版本为准（MAX17048 在部分版本通过 DTS compatible 自动启用，无需手动设置） |

**不改动文件**（上层服务接口稳定）：
- `motion_service.c/.h`
- `audio_service.c/.h`
- `light_service.c/.h`
- `rms_service.c/.h`
- `export_service.c/.h`
- `app_state_machine.c/.h`
- 所有单元测试文件

---

## 6. 验收标准

### 6.1 引脚修正验收
- [ ] DTS 编译无警告
- [ ] LED PWM 在真实硬件上可见（P0.28/P0.29/P0.30）
- [ ] UART 日志正常输出（P0.06 TX）
- [ ] SWD 调试接口正常连接（P0.25/P0.26）

### 6.2 BMI270 驱动验收
- [ ] `imu_init()` 读取 CHIP_ID == 0x24 并返回 true
- [ ] `imu_read_gyro()` 静止时返回 |gz| < 1°/s
- [ ] `imu_is_double_tap()` 在双击动作后返回 true
- [ ] fake 模式（`CONFIG_BMI270_FAKE=y`）下单元测试全部通过

### 6.3 PDM 驱动验收
- [ ] `mic_init()` 正常返回，无 DMIC 错误日志
- [ ] `mic_start()` 后 50ms 内 `mic_has_frame()` 返回 true
- [ ] 录制 10s 后帧计数 = 200（50ms/帧）
- [ ] fake 模式（`CONFIG_PDM_MIC_FAKE_MODE=y`）下行为不变

### 6.4 电量计驱动验收
- [ ] `fuel_gauge_init()` 正常返回（型号确认前允许返回骨架值）
- [ ] `fuel_gauge_get_soc()` 返回合理值（0-100）
- [ ] 低电量时 `fuel_gauge_get_alert()` 返回 true

### 6.5 端到端验收
- [ ] 完整状态机流程在真实硬件跑通：双击 → 旋转确认 → 录音 → 灯效联动 → 导出日志
- [ ] 所有现有单元测试保持通过（fake 模式）

---

## 7. 风险与注意事项

| 风险 | 说明 | 缓解措施 |
|------|------|--------|
| 电量计型号未确认 | 文档仅标注 "如MAX"，型号不明 | 骨架先用 MAX17048，型号确认后替换寄存器地址和配置 |
| BMI270 双击配置复杂 | 双击检测需写特征页寄存器，配置序列长 | 参考 BMI270 datasheet 附录，有标准初始化序列 |
| I2C 总线地址冲突 | IMU 和电量计在同一文档中标注不同总线 | 已拆分：IMU 走 I2C0（P1.08/P1.09），电量计走 I2C1（P0.20/P0.21） |
| PDM 时钟频率 | nRF52840 PDM 时钟需与麦克风规格匹配 | Goertek PDM 麦克风标准时钟 1MHz，与设计一致 |

---

## 8. 参考文档

- `docs/reference/37-设计-核心IC清单与引脚分配表.md` — 真实引脚来源
- `docs/superpowers/specs/2026-03-17-23ab-device-firmware-mvp-design.md` — MVP 架构设计
- `docs/superpowers/plans/bringup-checklist-23ab.md` — 硬件上电验证清单
- BMI270 Datasheet — 寄存器地址与初始化序列
- Zephyr DMIC API 文档 — `zephyr/drivers/audio/dmic.h`
