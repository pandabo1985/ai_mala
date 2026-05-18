# 23AB固件模块说明

本文档描述当前 23AB_02 / nRF54L15 固件中各模块的真实状态，重点区分“代码已经接入”和“真机能力已经闭环”。

---

## 模块列表

### 1. 蓝牙模块 (BLE)

**状态**: ✅ BLE 默认启用，待真机联调

**文件**:
- `firmware/src/services/ble_service.c/h`
- `firmware/src/services/ble_status_service.c/h`
- `firmware/src/services/ble_control_service.c/h`

**当前情况**:
- 已参与主工程构建
- 已接入广播、连接、状态通知、LED控制和设备命令
- 下一步应通过 nRF Connect 或等价工具验证广播、连接和特征值读写

---

### 2. 充电管理模块

**状态**: ⚠️ 驱动存在，但 V2 板上状态脚未接 MCU

**文件**:
- `firmware/src/drivers/drv_charger.c/h`

**当前情况**:
- 驱动支持读取 4054 状态脚
- 但 23AB_02 V2 原理图未将这些状态脚连接到 MCU
- 当前板上日志只能返回默认或回退状态，不能据此判断真实充电状态

---

### 3. 无线充电模块

**状态**: ⚠️ 接口保留，但当前板级无法观测

**文件**:
- `firmware/src/drivers/drv_wireless_charger.c/h`

**当前情况**:
- 代码中预留了 NU1680 状态/控制寄存器访问路径
- 当前评审版板级定义里 `i2c22` 为 disabled
- 在 23AB_02 V2 上，NU1680 更接近电源路径器件，而不是 MCU 可直接遥测的外设

---

### 4. 电量传感器模块

**状态**: ⚠️ 已接入主循环，寄存器映射和换算公式待 LP6248 数据手册确认

**文件**:
- `firmware/src/drivers/drv_fuel_gauge.c/h`
- `firmware/src/main.c`

**当前情况**:
- 主循环每 60 秒读取 SOC、电压和 charging 状态
- I2C_1 引脚已固定为 P1.08 / P1.07
- 但 LP6248 的寄存器地址、SOC 格式、电压换算和 charging 位解释仍待官方资料确认

---

### 5. NFC模块

**状态**: ✅ 代码已接入，待真机贴靠验证

**文件**:
- `firmware/src/drivers/drv_nfc.c/h`

**当前情况**:
- 使用 nRF54L15 内置 NFCT
- 默认会发布 `ARCH_BEAD v1.0.0` 文本消息
- 真机是否可读取，还需要结合天线、匹配网络和现场环境验证

---

### 6. LED驱动模块

**状态**: ✅ 单总线 LED 驱动已接入

**文件**:
- `firmware/src/drivers/drv_led_strip.c/h`
- `firmware/src/services/light_service.c/h`

**当前情况**:
- 按当前板级定义使用 P1.12 单总线数字 LED
- 不再是旧板文档中的 PWM 三路 RGB 方案
- 安全模式下会以红灯闪烁作为故障指示

---

### 7. IMU传感器模块

**状态**: ✅ BMI1720 初始化路径已接入，待真机验证

**文件**:
- `firmware/src/drivers/drv_bmi1720.c/h`
- `firmware/src/services/motion_service.c/h`

**当前情况**:
- 使用 I2C_0：P2.01 / P2.05
- 启动后会读取 chip ID，目标值为 `0x1B`
- 双击检测与陀螺仪数据路径已在代码中接好，仍需真机行为验证

---

### 8. PDM麦克风模块

**状态**: ✅ PDM 初始化路径已接入，待真机验证

**文件**:
- `firmware/src/drivers/drv_pdm_mic.c/h`
- `firmware/src/services/audio_service.c/h`

**当前情况**:
- 使用 P1.06 / P2.10
- 当前自检只验证 `mic_init()` 是否成功
- 尚未形成“真机采样质量”级别的自动验证闭环

---

## 初始化顺序

当前主程序初始化顺序如下：

1. `board_init()`
2. `drv_log_init()`
3. `init_watchdog()`
4. `board_self_test_run()`
5. `ble_service_init()` 及相关 BLE 服务
6. `fuel_gauge_init()`
7. `charger_init()`
8. `wireless_charger_init()`
9. `led_init()`
10. `nfc_init()`
11. `imu_init()`
12. `mic_init()`
13. `app_init()`

---

## 当前自检范围

当前 `board_self_test_run()` 只覆盖：

- `mic_init()`，失败为 fatal
- `fuel_gauge_init()`，失败为 non-fatal

这意味着当前自检**不会**直接证明：

- LED 协议时序正常
- IMU 通信正常
- BLE 可连接
- NFC 可读
- 电量数据可信

---

## 主循环任务

**10ms tick**:
- `app_tick_10ms()`
- `light_service_tick()`

**60s 轮询**:
- 电量数据读取
- 充电状态读取
- 无线充电状态读取
- BLE 电池状态同步

---

## 配置说明

### `prj.conf` 关键点

```ini
CONFIG_GPIO=y
CONFIG_I2C=y
CONFIG_AUDIO=y
CONFIG_AUDIO_DMIC=y
CONFIG_BLE_ENABLED=y
CONFIG_BT=y
CONFIG_NFC_T2T_NRFXLIB=y
```

说明：

- BLE 默认启用，不需要手动“取消注释”
- PDM fake mode 当前默认关闭
- NFC Type 2 Tag 支持默认编译进主工程

### 设备树关键点

```dts
rgb_led: led-strip { gpios = <&gpio1 12 GPIO_ACTIVE_HIGH>; };
imu: bmi1720@68 { reg = <0x68>; };
fuel_gauge: lp6248@36 { reg = <0x36>; };
&i2c22 { status = "disabled"; };
&pdm20 { status = "okay"; };
&nfct { status = "okay"; };
```

---

## 故障排除

### RTT 是首选日志入口

23AB_02 V2 评审版使用 RTT 作为 bring-up 日志路径，不应再沿用旧 UART bring-up 文档。

### 看到 fuel gauge 警告不等于整机失败

如果日志提示：

```text
[TEST] fuel gauge not detected (check I2C_1 P1.08/P1.07) - non-fatal
```

说明当前电量计通信还未闭环，但不会阻止系统继续启动。

### 看到 charger / wireless 默认状态不等于硬件真的空闲

在当前板级下，4054 和 NU1680 都缺少完整的 MCU 观测路径，默认状态只能用于说明“当前无可读状态源”，不能直接当作硬件结论。

---

## 调试资料

- `docs/hardware/23AB_02_circuit_analysis.md`
- `docs/hardware/23AB_02_PIN_MAPPING_GUIDE.md`
- `docs/hardware/23AB_02_BRINGUP_DEBUG_GUIDE.html`
- `firmware/tests/hil/README.md`

---

**最后更新**: 2026-05-18
