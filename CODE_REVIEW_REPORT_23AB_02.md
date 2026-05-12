# 23AB_02 固件代码审查报告

## 审查范围

基于 `docs/hardware/23AB_02_circuit_analysis.md` 硬件分析文档，逐模块审查固件实现的正确性。

**审查日期**: 2026-05-12  
**硬件版本**: 23AB_02 V2  
**MCU平台**: nRF54L15

---

## 审查结果总览

| 模块 | 状态 | 关键问题数 | 建议数 |
|------|------|-----------|--------|
| 板级配置 | ✅ 正确 | 0 | 1 |
| LED驱动 | ✅ 正确 | 0 | 2 |
| IMU驱动 | ✅ 正确 | 0 | 1 |
| 电量计驱动 | ⚠️ 需验证 | 1 | 2 |
| PDM麦克风 | ✅ 正确 | 0 | 1 |
| NFC驱动 | ✅ 正确 | 0 | 1 |
| 充电管理 | ✅ 正确 | 0 | 1 |
| 无线充电 | ✅ 正确 | 0 | 1 |
| DeviceTree | ⚠️ 需修正 | 1 | 0 |

---

## 1. 板级配置 (board_config.c/h)

### ✅ 正确实现

**引脚配置验证**:
```c
static const board_config_t g_board_config = {
    .led_din_pin = 12,    /* P1.12 ✓ 与文档一致 */
    .imu_scl_pin = 1,     /* P2.01 ✓ 与文档一致 */
    .imu_sda_pin = 5,     /* P2.05 ✓ 与文档一致 */
    .mic_clk_pin = 6,     /* P1.06 ✓ 与文档一致 */
    .mic_data_pin = 10,   /* P2.10 ✓ 与文档一致 */
    .fuel_scl_pin = 8,    /* P1.08 ✓ 与文档一致 */
    .fuel_sda_pin = 7,    /* P1.07 ✓ 与文档一致 */
    .use_rtt_log = true,  /* ✓ 正确，UART引脚不可用 */
};
```

**编译时检查**:
```c
BUILD_ASSERT(IS_ENABLED(CONFIG_LOG_BACKEND_RTT),
             "cb23_nrf54l15 requires RTT logging because UART pins are unavailable");
BUILD_ASSERT(!IS_ENABLED(CONFIG_UART_CONSOLE),
             "cb23_nrf54l15 must not enable UART console; P1.12 is LED DIN");
```

✅ **所有引脚配置与硬件文档完全一致**

### 💡 建议

1. **增加引脚复用冲突检查**: 在编译时验证P1.06、P1.07、P1.08的ADC功能未被启用
   ```c
   BUILD_ASSERT(!IS_ENABLED(CONFIG_ADC_NRFX_ADC),
                "P1.06/P1.07/P1.08 are used for I2C/PDM, cannot use ADC");
   ```

---

## 2. LED驱动 (drv_led_strip.c)

### ✅ 正确实现

**引脚配置**:
- DeviceTree中配置为 `<&gpio1 12 GPIO_ACTIVE_HIGH>` ✓
- 代码正确解析GPIO端口和引脚号
- 使用WS2812协议时序（T0H=350ns, T0L=800ns, T1H=700ns, T1L=600ns）

**关键实现**:
```c
static const uint32_t led_pin_number = NRF_GPIO_PIN_MAP(LED_GPIO_PORT_NUM, 
                                                         DT_GPIO_PIN(LED_NODE, gpios));
```

✅ **LED引脚P1.12配置正确，单总线协议实现符合规范**

### 💡 建议

1. **时序精度验证**: 建议在实际硬件上用示波器验证时序，特别是在BLE活动期间
   - 文档4.5节提到："单总线时序对中断延迟和时钟精度敏感"
   - 当前使用`irq_lock()`保护，但需要验证BLE协议栈是否会影响

2. **颜色映射验证**: 当前使用`<LED_COLOR_ID_GREEN LED_COLOR_ID_RED LED_COLOR_ID_BLUE>`
   - 需要在实际LED上验证颜色顺序是否正确（可能是GRB或RGB）

---

## 3. IMU驱动 (drv_bmi1720.c)

### ✅ 正确实现

**I2C配置**:
- I2C地址: 0x68 ✓
- 使用I2C_0总线（P2.01/P2.05）✓
- 轮询模式，未使用中断 ✓

**初始化流程**:
```c
/* 验证芯片ID */
if (chip_id != BMI1720_CHIP_ID_VALUE) {  // 0x1B
    LOG_ERR("Invalid chip ID: 0x%02X", chip_id);
    return false;
}

/* 配置陀螺仪: ODR 50Hz, ±2000°/s */
i2c_reg_write_byte(i2c_dev, BMI1720_I2C_ADDR, BMI1720_REG_GYR_CONF, 0xA8);
```

✅ **IMU驱动实现正确，符合文档4.6节要求**

### 💡 建议

1. **轮询周期配置**: 文档建议100-500ms轮询周期
   - 当前代码未明确轮询周期，建议在motion_service中确认实际轮询间隔
   - 验证是否符合功耗目标

---

## 4. 电量计驱动 (drv_fuel_gauge.c)

### ⚠️ 需要验证

**I2C配置**:
- I2C地址: 0x36 ✓
- 使用I2C_1总线（P1.08/P1.07）✓
- 轮询模式，未使用ALRT中断 ✓

**❗ 关键问题: 寄存器映射未验证**

```c
#define LP6248_REG_VCELL         0x02
#define LP6248_REG_SOC           0x04
#define LP6248_REG_MODE          0x06
#define LP6248_REG_VERSION       0x08
#define LP6248_REG_CONFIG        0x0C
```

**问题**: 
- 文档4.8节明确指出："LP6248需要全新驱动，不能沿用MAX系列库仑计寄存器映射"
- 当前寄存器地址**可能不正确**，需要参考LP6248数据手册验证

**电压转换公式**:
```c
return (vcell * 78125) / 1000000;  // 需要验证此公式是否正确
```

### 🔴 必须修复

1. **获取LP6248数据手册**，验证以下内容：
   - 寄存器地址映射
   - 电压/电量的LSB值和转换公式
   - MODE寄存器的充电状态位定义
   - CONFIG寄存器的初始化值

2. **充电状态检测**: 当前通过MODE寄存器bit 0判断，需要确认是否正确
   ```c
   return (mode & 0x0001) != 0;  // 需要验证
   ```

### 💡 建议

1. **增加寄存器读取验证**: 在初始化时读取VERSION寄存器，确认芯片通信正常
2. **错误处理**: 当I2C读取失败时，应该有降级策略（如返回上次有效值）

---

## 5. PDM麦克风驱动 (drv_pdm_mic.c)

### ✅ 正确实现

**引脚配置**:
- PDM_CLK: P1.06 ✓
- PDM_DIN: P2.10 ✓
- 采样率: 8kHz ✓
- 帧大小: 400 samples (50ms) ✓

**DeviceTree配置验证**:
```c
dmic_dev = DEVICE_DT_GET(DT_NODELABEL(pdm20));
```

对应DTS中的配置正确：
```dts
pdm20_default: pdm20_default {
    group1 {
        psels = <NRF_PSEL(PDM_CLK, 1, 6)>,
                <NRF_PSEL(PDM_DIN, 2, 10)>;
    };
};
```

✅ **PDM配置正确，符合文档4.7节要求**

### 💡 建议

1. **时钟频率验证**: 当前配置为1-3.5MHz范围
   - 建议在实际硬件上验证MSM261的最佳时钟频率
   - 文档提到："PDM时钟频率、采样率和声道选择需要按MSM261数据手册配置"

---

## 6. NFC驱动 (drv_nfc.c)

### ✅ 正确实现

**引脚配置**:
- NFC1: P1.02 ✓
- NFC2: P1.03 ✓
- 使用nRF54L15内置NFC外设 ✓

**实现方式**:
- 使用Nordic NFC T2T库
- NDEF消息编码
- 支持设备信息和蓝牙配对信息

✅ **NFC实现正确，符合文档4.9节要求**

### 💡 建议

1. **天线调谐验证**: 文档提到需要13.56MHz调谐
   - 建议使用网络分析仪验证天线匹配
   - 测试NFC识别距离是否符合要求

---

## 7. 充电管理 (drv_charger.c)

### ✅ 正确实现

**4054充电芯片**:
- 文档明确指出："当前V2引脚表没有列出MCU读取4054状态的GPIO"
- 代码正确处理了GPIO未连接的情况：
  ```c
  if (!bat_full_gpio.port || !chrg_gpio.port) {
      log_info("[CHARGER] 4054 status pins are not connected in 23AB_02 V2");
      initialized = true;
      return true;  // Fake mode
  }
  ```

✅ **充电驱动正确处理了V2版本的硬件限制**

### 💡 建议

1. **充电电流确认**: 文档4.2节提到需要根据PROG电阻计算充电电流
   - 建议在测试时测量实际充电电流
   - 验证是否符合电池规格

---

## 8. 无线充电 (drv_wireless_charger.c)

### ✅ 正确实现

**NU1680配置**:
- 文档明确："V2未分配到MCU，固件默认不应假设可通过I2C控制U2"
- 代码正确处理：
  ```c
  if (!i2c_dev) {
      log_info("[WIRELESS] NU1680 status bus not connected in 23AB_02 V2");
      initialized = true;
      return true;  // Fake mode
  }
  ```

✅ **无线充电驱动正确处理了V2版本的硬件限制**

### 💡 建议

1. **预留I2C22支持**: 代码已经预留了I2C22的寄存器操作
   - 如果后续版本连接NU1680的I2C，需要验证寄存器映射
   - 当前注释提醒："Register map must be validated before enabling this path"

---

## 9. DeviceTree配置 (cb23_nrf54l15_nrf54l15_cpuapp.dts)

### ⚠️ 发现问题

**❗ I2C22引脚配置错误**:

```dts
i2c22_default: i2c22_default {
    group1 {
        psels = <NRF_PSEL(TWIM_SDA, 0, 1)>,
                <NRF_PSEL(TWIM_SCL, 1, 8)>;  // ❌ 错误！
    };
};
```

**问题**: 
- SCL配置为P1.8，但P1.8已经被I2C_1（电量计）使用
- 这会导致引脚冲突

**修正建议**:
由于I2C22（NU1680）在V2版本中未连接到MCU，应该保持`status = "disabled"`，引脚配置可以使用占位值或注释说明：

```dts
&i2c22 {
    compatible = "nordic,nrf-twim";
    status = "disabled";  /* NU1680 I2C not connected in 23AB_02 V2 */
    /* Placeholder pins - not actually used */
    pinctrl-0 = <&i2c22_default>;
    pinctrl-1 = <&i2c22_sleep>;
    pinctrl-names = "default", "sleep";
};
```

### ✅ 其他配置正确

**I2C20 (IMU)**:
```dts
psels = <NRF_PSEL(TWIM_SDA, 2, 5)>,  /* P2.05 ✓ */
        <NRF_PSEL(TWIM_SCL, 2, 1)>;  /* P2.01 ✓ */
```

**I2C21 (电量计)**:
```dts
psels = <NRF_PSEL(TWIM_SDA, 1, 7)>,  /* P1.07 ✓ */
        <NRF_PSEL(TWIM_SCL, 1, 8)>;  /* P1.08 ✓ */
```

**PDM20 (麦克风)**:
```dts
psels = <NRF_PSEL(PDM_CLK, 1, 6)>,   /* P1.06 ✓ */
        <NRF_PSEL(PDM_DIN, 2, 10)>;  /* P2.10 ✓ */
```

**LED**:
```dts
gpios = <&gpio1 12 GPIO_ACTIVE_HIGH>; /* P1.12 ✓ */
```

---

## 10. 缺失的功能模块

根据硬件文档，以下模块在代码中未找到对应实现：

### ⚠️ U1 7133 LDO电源管理

**文档4.3节**提到：
- U1将+BAT转换为+3V0
- 需要确认7133的最大输出电流、压差、静态电流
- 电池低压时，LDO压差会影响+3V0稳定性

**建议**: 
- 增加电源监控功能，检测+3V0电压
- 在低电量场景下测试系统稳定性

### ⚠️ 蓝牙天线匹配

**文档4.10节**提到：
- 射频走线和天线区域需要保持阻抗控制
- 匹配值应以实测网络分析仪结果为准
- nRF54L15平台迁移后需要重新验证

**建议**:
- 进行射频性能测试
- 验证BLE发射功率和接收灵敏度

---

## 总结与行动项

### 🔴 必须修复（阻塞问题）

1. **LP6248电量计寄存器映射验证**
   - 获取LP6248数据手册
   - 验证并修正寄存器地址和转换公式
   - 优先级：**高**
   - 责任人：固件工程师
   - 截止日期：硬件测试前

2. **DeviceTree I2C22引脚冲突**
   - 修正I2C22的引脚配置或添加注释说明
   - 优先级：**中**
   - 责任人：固件工程师
   - 截止日期：下次编译前

### 💡 建议改进（非阻塞）

1. **LED时序验证** - 用示波器验证WS2812时序
2. **IMU轮询周期优化** - 根据功耗目标调整
3. **PDM时钟频率调优** - 参考MSM261数据手册
4. **NFC天线调谐** - 使用网络分析仪验证
5. **充电电流测量** - 验证PROG电阻设置
6. **电源监控** - 增加+3V0电压监测
7. **射频性能测试** - 验证BLE天线匹配

### ✅ 已正确实现

- 板级引脚配置完全正确
- LED单总线驱动实现正确
- IMU I2C配置和轮询模式正确
- PDM麦克风配置正确
- NFC驱动实现正确
- 充电和无线充电驱动正确处理了V2硬件限制

---

## 附录：引脚使用汇总

| 引脚 | 功能 | 复用冲突 | 状态 |
|------|------|----------|------|
| P1.02 | NFC1 | - | ✅ |
| P1.03 | NFC2 | - | ✅ |
| P1.06 | PDM_CLK | AIN2 (已占用) | ✅ |
| P1.07 | I2C_1 SDA (电量计) | AIN3 (已占用) | ✅ |
| P1.08 | I2C_1 SCL (电量计) | EXTREF/CLK16M (已占用) | ✅ |
| P1.12 | LED DIN | ASI[3]/AIN5 (已占用) | ✅ |
| P2.01 | I2C_0 SCL (IMU) | - | ✅ |
| P2.05 | I2C_0 SDA (IMU) | - | ✅ |
| P2.10 | PDM_DIN | - | ✅ |

**所有引脚配置与硬件文档完全一致** ✅

---

**审查人**: Claude (AI Code Reviewer)  
**审查完成时间**: 2026-05-12
