# 23AB固件模块说明

本文档说明23AB固件中各个硬件模块的实现状态和使用方法。

---

## 模块列表

### 1. 蓝牙模块 (BLE)

**状态**: ✅ 代码完成，⏳ 待配置

**文件**:
- `firmware/src/services/ble_service.c/h` - BLE核心服务
- `firmware/src/services/ble_status_service.c/h` - 状态服务
- `firmware/src/services/ble_control_service.c/h` - 控制服务

**功能**:
- BLE广播和连接管理
- 电池和IMU状态通知
- LED控制和设备命令

**启用方法**: 见 `docs/交付文档.md` 配置指南

---

### 2. 充电管理模块

**状态**: ✅ MVP完成，⏳ 使用fake模式

**文件**:
- `firmware/src/drivers/drv_charger.c/h`

**功能**:
- 充电状态检测（未充电/充电中/充满）
- 充电进度估算
- 4054芯片GPIO驱动

**使用**:
```c
charger_init();
charge_status_t status = charger_get_status();
uint8_t progress = charger_get_progress();
```

---

### 3. 无线充电模块

**状态**: ✅ MVP完成，⏳ 使用fake模式

**文件**:
- `firmware/src/drivers/drv_wireless_charger.c/h`

**功能**:
- 无线充电检测
- 接收功率监控
- 线圈温度监控
- NU1680芯片I2C驱动

**使用**:
```c
wireless_charger_init();
bool has_power = wireless_charger_has_power();
uint16_t power = wireless_charger_get_power_mw();
int8_t temp = wireless_charger_get_temperature();
```

---

### 4. 电量传感器模块

**状态**: ✅ 完全集成

**文件**:
- `firmware/src/drivers/drv_fuel_gauge.c/h` (已有)
- `firmware/src/main.c` (集成)

**功能**:
- 电池电量读取（SOC）
- 电池电压读取
- 充电状态检测
- 低电量保护（<5%）

**使用**:
```c
fuel_gauge_init();
uint8_t soc = fuel_gauge_get_soc();
uint16_t voltage = fuel_gauge_get_voltage_mv();
bool charging = fuel_gauge_is_charging();
```

---

### 5. NFC模块

**状态**: ✅ MVP完成，⏳ 使用fake模式

**文件**:
- `firmware/src/drivers/drv_nfc.c/h`

**功能**:
- NFC标签模拟
- 设备信息消息
- 蓝牙配对信息
- 自定义消息支持

**使用**:
```c
nfc_init();
nfc_set_device_info("ARCH_BEAD", "1.0.0");
nfc_enable(true);
```

---

### 6. LED驱动模块

**状态**: ✅ 已有

**文件**:
- `firmware/src/drivers/drv_led_strip.c/h`
- `firmware/src/services/light_service.c/h`

**功能**:
- LED控制
- 呼吸灯效果
- GPIO测试模式

---

### 7. IMU传感器模块

**状态**: ✅ 已有

**文件**:
- `firmware/src/drivers/drv_bmi1720.c/h`
- `firmware/src/services/motion_service.c/h`

**功能**:
- 6轴IMU数据读取
- 陀螺仪数据
- 双击检测

---

### 8. PDM麦克风模块

**状态**: ✅ 已有

**文件**:
- `firmware/src/drivers/drv_pdm_mic.c/h`
- `firmware/src/services/audio_service.c/h`

**功能**:
- PDM音频采集
- 麦克风数据读取

---

## 模块依赖关系

```
main.c
├── fuel_gauge (电量传感器)
├── charger (充电管理)
├── wireless_charger (无线充电)
├── nfc (NFC)
├── ble_service (蓝牙核心)
│   ├── ble_status_service (状态服务)
│   └── ble_control_service (控制服务)
├── light_service (LED)
├── motion_service (IMU)
└── audio_service (麦克风)
```

---

## 初始化顺序

1. `board_init()` - 板级初始化
2. `drv_log_init()` - 日志初始化
3. `init_watchdog()` - 看门狗初始化
4. `board_self_test_run()` - 自检
5. `fuel_gauge_init()` - 电量传感器
6. `charger_init()` - 充电管理
7. `wireless_charger_init()` - 无线充电
8. `nfc_init()` - NFC
9. `app_init()` - 应用初始化

---

## 主循环任务

**10ms tick**:
- `app_tick_10ms()` - 应用状态机
- `light_service_tick()` - LED服务

**60s 轮询**:
- 电池状态检查
- 充电状态检查
- 无线充电状态检查

**1s 测试**:
- LED测试切换

---

## Fake模式说明

部分模块支持fake模式，即使硬件未连接也能编译运行：

- **充电管理**: GPIO未配置时返回默认状态
- **无线充电**: I2C未配置时返回无电源状态
- **NFC**: 外设未配置时消息存储在内存

**优点**:
- 无硬件也能开发测试
- CI/CD自动化测试
- 快速原型验证

---

## 配置说明

### prj.conf 关键配置

```ini
# GPIO
CONFIG_GPIO=y

# I2C
CONFIG_I2C=y

# 日志
CONFIG_LOG=y
CONFIG_LOG_DEFAULT_LEVEL=3

# 蓝牙（已注释）
# CONFIG_BT=y
# CONFIG_BT_PERIPHERAL=y
```

### 设备树配置

```dts
&i2c20 {
    imu: bmi1720@68 { ... };
};

&i2c21 {
    fuel_gauge: lp6248@36 { ... };
};

&i2c22 {
    wireless_charger: nu1680@61 { ... };
};

&pdm20 {
    status = "okay";
};
```

---

## 故障排除

### 模块初始化失败

检查日志输出：
```
[MODULE] Initializing ...
[MODULE] ... initialized (fake mode)
```

如果看到"fake mode"，说明硬件未配置。

### I2C通信失败

```bash
# 检查I2C设备
i2cdetect -y 0
```

### GPIO读取失败

检查设备树中GPIO配置是否正确。

---

## 性能指标

| 模块 | 初始化时间 | 功耗 | 内存 |
|------|-----------|------|------|
| 充电管理 | <1ms | ~0μA | ~100B |
| 无线充电 | <10ms | ~50μA | ~200B |
| NFC | <5ms | ~100μA | ~300B |
| BLE | <100ms | ~5mA | ~10KB |

---

## 扩展指南

### 添加新模块

1. 创建驱动文件 `drv_xxx.c/h`
2. 实现标准接口：
   ```c
   bool xxx_init(void);
   status_t xxx_get_status(void);
   bool xxx_enable(bool enable);
   ```
3. 在 `main.c` 中初始化
4. 添加到 `CMakeLists.txt`

### 添加新BLE服务

1. 创建服务文件 `ble_xxx_service.c/h`
2. 定义UUID和特征值
3. 实现GATT回调
4. 在 `main.c` 中初始化

---

**最后更新**: 2026-05-06  
**维护者**: ARCH BEAD技术团队
