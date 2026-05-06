# 23AB剩余功能完成设计文档

**日期**: 2026-05-06  
**设计者**: Claude AI  
**项目**: ARCH BEAD 23AB固件  
**版本**: V1.0  

---

## 设计目标

基于综合审查报告，完成23AB固件的剩余功能，使固件达到100%完成度。

### 目标功能

1. ✅ 充电管理GPIO配置
2. ✅ 蓝牙功能启用
3. ✅ 无线充电驱动完善
4. ✅ NFC功能配置

---

## 实施方案

采用**方案A：按优先级顺序实现**

### 优先级划分

**P0（必须完成）**：
- 充电管理GPIO配置
- 蓝牙功能启用

**P1（尽力完成）**：
- 无线充电驱动完善

**P2（可选）**：
- NFC功能配置

### 实施顺序

```
阶段1: 充电管理GPIO (0.5天)
   ↓
阶段2: 蓝牙功能启用 (1天)
   ↓
阶段3: 无线充电完善 (0.5天)
   ↓
阶段4: NFC功能配置 (1天)
```

**总预计时间**: 2-3天

---

## 阶段1：充电管理GPIO配置

### 当前状态

**已实现**：
- ✅ 完整的GPIO读取逻辑 (`drv_charger.c:83-105`)
- ✅ Fake模式切换机制 (`drv_charger.c:74-76`)
- ✅ 充电状态判断逻辑
- ✅ 充电进度估算

**缺少**：
- ❌ 设备树GPIO配置
- ❌ GPIO初始化代码未启用

### 设计方案

#### 1. 设备树配置

在 `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts` 中添加：

```dts
/ {
    charger_gpios {
        compatible = "gpio-keys";
        bat_full: bat-full {
            gpios = <&gpio0 10 GPIO_ACTIVE_LOW>;
            label = "Battery Full";
        };
        chrg: chrg {
            gpios = <&gpio0 11 GPIO_ACTIVE_LOW>;
            label = "Charging";
        };
        prog: prog {
            gpios = <&gpio0 12 GPIO_ACTIVE_LOW>;
            label = "Charge Progress";
        };
    };
};
```

#### 2. 驱动代码修改

在 `firmware/src/drivers/drv_charger.c` 中：

**修改点1**: 使用设备树宏定义GPIO
```c
/* GPIO pins from device tree */
#define BAT_FULL_NODE DT_NODELABEL(bat_full)
#define CHRG_NODE DT_NODELABEL(chrg)
#define PROG_NODE DT_NODELABEL(prog)

#if DT_NODE_EXISTS(BAT_FULL_NODE)
static const struct gpio_dt_spec bat_full_gpio = GPIO_DT_SPEC_GET(BAT_FULL_NODE, gpios);
#else
static const struct gpio_dt_spec bat_full_gpio = {0};
#endif

#if DT_NODE_EXISTS(CHRG_NODE)
static const struct gpio_dt_spec chrg_gpio = GPIO_DT_SPEC_GET(CHRG_NODE, gpios);
#else
static const struct gpio_dt_spec chrg_gpio = {0};
#endif

#if DT_NODE_EXISTS(PROG_NODE)
static const struct gpio_dt_spec prog_gpio = GPIO_DT_SPEC_GET(PROG_NODE, gpios);
#else
static const struct gpio_dt_spec prog_gpio = {0};
#endif
```

**修改点2**: 启用GPIO初始化（取消注释第40-63行）
```c
bool charger_init(void)
{
    log_info("[CHARGER] Initializing 4054 charger driver");

    /* Check if GPIO specs are valid */
    if (!bat_full_gpio.port || !chrg_gpio.port) {
        log_warn("[CHARGER] GPIO pins not configured in device tree");
        log_warn("[CHARGER] Using fake mode");
        initialized = true;
        return true;
    }

    /* Check if devices are ready */
    if (!device_is_ready(bat_full_gpio.port)) {
        log_error("[CHARGER] BAT_FULL GPIO device not ready");
        return false;
    }

    if (!device_is_ready(chrg_gpio.port)) {
        log_error("[CHARGER] CHRG GPIO device not ready");
        return false;
    }

    /* Configure GPIO pins as inputs */
    int ret = gpio_pin_configure_dt(&bat_full_gpio, GPIO_INPUT);
    if (ret < 0) {
        log_error("[CHARGER] Failed to configure BAT_FULL pin");
        return false;
    }

    ret = gpio_pin_configure_dt(&chrg_gpio, GPIO_INPUT);
    if (ret < 0) {
        log_error("[CHARGER] Failed to configure CHRG pin");
        return false;
    }

    if (prog_gpio.port) {
        ret = gpio_pin_configure_dt(&prog_gpio, GPIO_INPUT);
        if (ret < 0) {
            log_warn("[CHARGER] Failed to configure PROG pin (optional)");
        }
    }

    initialized = true;
    log_info("[CHARGER] Charger driver initialized");
    return true;
}
```

#### 3. 充电状态逻辑

保持现有逻辑不变（第67-145行），已经完整实现：
- BAT_FULL = LOW → 充满
- CHRG = LOW → 充电中
- 两者都HIGH → 未充电

### 测试验证

1. 编译验证：`./build.sh`
2. 日志检查：查看初始化日志
3. 状态测试：连接充电器，验证状态变化
4. Fake模式：如果GPIO未配置，自动降级到fake模式

### 成功标准

- ✅ 编译通过
- ✅ GPIO初始化成功
- ✅ 能读取充电状态
- ✅ Fake模式作为备选

---

## 阶段2：蓝牙功能启用

### 当前状态

**已实现**：
- ✅ 完整的BLE服务代码 (`ble_service.c`)
- ✅ 状态服务 (`ble_status_service.c`)
- ✅ 控制服务 (`ble_control_service.c`)
- ✅ 标准Zephyr蓝牙API
- ✅ 连接回调和状态管理
- ✅ prj.conf配置已准备 (第48-57行)

**缺少**：
- ❌ prj.conf配置被注释
- ❌ main.c初始化被注释
- ❌ CMakeLists.txt源文件被注释

### 设计方案

#### 1. 分步启用策略

**步骤1：最小配置**

在 `firmware/prj.conf` 中取消注释：
```ini
# Bluetooth - Minimal configuration
CONFIG_BT=y
CONFIG_BT_PERIPHERAL=y
CONFIG_BT_DEVICE_NAME="ARCH_BEAD"
```

编译测试，如果失败，根据错误信息添加必要配置。

**步骤2：添加控制器配置（如需要）**

根据nRF54L15要求，可能需要：
```ini
# Bluetooth Controller (根据编译错误添加)
# CONFIG_BT_LL_SW_SPLIT=y
# 或
# CONFIG_BT_CTLR=y
# 或其他nRF54L15特定配置
```

**步骤3：启用GATT服务**

```ini
CONFIG_BT_MAX_CONN=1
CONFIG_BT_GATT_SERVICE_CHANGED=y
CONFIG_BT_DIS=y
CONFIG_BT_BAS=y
```

#### 2. 主循环集成

在 `firmware/src/main.c` 中取消注释：

```c
// 头文件
#include "services/ble_service.h"
#include "services/ble_status_service.h"
#include "services/ble_control_service.h"

// 初始化代码（在main函数中）
if (!ble_service_init()) {
    log_error("[BOOT] BLE service init failed");
}
if (!ble_status_service_init()) {
    log_error("[BOOT] BLE status service init failed");
}
if (!ble_control_service_init()) {
    log_error("[BOOT] BLE control service init failed");
}
```

#### 3. CMakeLists.txt配置

在 `firmware/CMakeLists.txt` 中取消注释：

```cmake
# BLE Services
src/services/ble_service.c
src/services/ble_status_service.c
src/services/ble_control_service.c
```

#### 4. 设备树配置（如需要）

如果编译要求，在设备树中添加：
```dts
&radio {
    status = "okay";
};
```

### 渐进式验证

1. **第1次编译**：只启用 CONFIG_BT=y
   - 如果失败，查看错误信息
   - 根据错误添加必要的控制器配置

2. **第2次编译**：添加PERIPHERAL和DEVICE_NAME
   - 验证基础蓝牙栈可用

3. **第3次编译**：启用GATT服务
   - 验证服务注册成功

4. **第4次编译**：集成到main.c
   - 验证完整功能

### 测试验证

1. **编译验证**：`./build.sh`
2. **广播测试**：使用手机蓝牙扫描，查找"ARCH_BEAD"
3. **连接测试**：手机连接设备
4. **服务测试**：读取设备信息服务
5. **通知测试**：接收电池状态通知

### 成功标准

- ✅ 编译通过
- ✅ BLE广播可见
- ✅ 手机可以连接
- ✅ 可以读取设备信息
- ✅ 可以接收状态通知

### 风险和备选方案

**风险1**：nRF54L15蓝牙控制器配置不明确
- **应对**：查看编译错误，搜索Nordic文档
- **备选**：先实现基础广播，服务功能后续完善

**风险2**：编译错误难以解决
- **应对**：逐步启用配置，定位问题
- **备选**：暂时禁用复杂服务，只保留基础功能

---

## 阶段3：无线充电驱动完善

### 当前状态

**已实现**：
- ✅ I2C通信框架完整
- ✅ 寄存器读写函数
- ✅ Fake模式支持
- ✅ 设备树I2C22已配置
- ✅ 基础功率和温度读取

**需要改进**：
- ⚠️ 寄存器地址使用示例值
- ⚠️ 计算公式需要验证

### 设计方案

#### 1. 保守增强策略

**不做破坏性修改**，只做以下增强：

**增强1：添加寄存器dump功能**

在 `firmware/src/drivers/drv_wireless_charger.c` 中添加：

```c
/* Dump all registers for debugging */
void wireless_charger_dump_registers(void)
{
    if (!i2c_dev || !device_is_ready(i2c_dev)) {
        log_error("[WIRELESS] I2C device not ready");
        return;
    }

    log_info("[WIRELESS] Register dump:");
    for (uint8_t reg = 0x00; reg <= 0x10; reg++) {
        uint8_t value;
        int ret = nu1680_read_reg(reg, &value);
        if (ret == 0) {
            log_info("[WIRELESS]   Reg 0x%02X = 0x%02X", reg, value);
        }
    }
}
```

**增强2：改进寄存器定义注释**

```c
/* NU1680 register addresses
 * NOTE: These are example values based on typical wireless charging ICs
 * TODO: Update with actual NU1680 datasheet values when available
 * 
 * Typical wireless charging IC register map:
 * 0x00: Chip ID / Version
 * 0x01: Status register (charging state, faults)
 * 0x02-0x03: Output voltage (16-bit, LSB first)
 * 0x04-0x05: Output current (16-bit, LSB first)
 * 0x06: Temperature
 * 0x10: Control register
 */
#define NU1680_REG_CHIP_ID      0x00
#define NU1680_REG_STATUS       0x01
#define NU1680_REG_VOUT_LSB     0x02
#define NU1680_REG_VOUT_MSB     0x03
#define NU1680_REG_IOUT_LSB     0x04
#define NU1680_REG_IOUT_MSB     0x05
#define NU1680_REG_TEMP         0x06
#define NU1680_REG_CONTROL      0x10
```

**增强3：改进功率计算**

```c
uint16_t wireless_charger_get_power_mw(void)
{
    if (!initialized) {
        return 0;
    }

    if (!i2c_dev || !device_is_ready(i2c_dev)) {
        return 0;  // Fake mode
    }

    uint8_t vout_lsb, vout_msb, iout_lsb, iout_msb;
    
    if (nu1680_read_reg(NU1680_REG_VOUT_LSB, &vout_lsb) != 0 ||
        nu1680_read_reg(NU1680_REG_VOUT_MSB, &vout_msb) != 0 ||
        nu1680_read_reg(NU1680_REG_IOUT_LSB, &iout_lsb) != 0 ||
        nu1680_read_reg(NU1680_REG_IOUT_MSB, &iout_msb) != 0) {
        return 0;
    }

    /* Combine bytes to 16-bit values */
    uint16_t voltage_raw = (vout_msb << 8) | vout_lsb;
    uint16_t current_raw = (iout_msb << 8) | iout_lsb;

    /* Convert to actual values
     * NOTE: These conversion factors are typical for wireless charging ICs
     * TODO: Verify with NU1680 datasheet
     * Typical: Voltage LSB = 10mV, Current LSB = 10mA
     */
    uint16_t voltage_mv = voltage_raw * 10;  // 10mV per LSB
    uint16_t current_ma = current_raw * 10;  // 10mA per LSB

    /* Calculate power in mW */
    uint32_t power_mw = ((uint32_t)voltage_mv * current_ma) / 1000;

    return (uint16_t)power_mw;
}
```

**增强4：添加调试接口到头文件**

在 `firmware/src/drivers/drv_wireless_charger.h` 中添加：

```c
/**
 * @brief Dump all registers for debugging
 * 
 * Useful for hardware debugging and verifying register addresses.
 */
void wireless_charger_dump_registers(void);
```

#### 2. 保持现有功能

- ✅ 保持fake模式
- ✅ 保持I2C通信框架
- ✅ 保持错误处理
- ✅ 保持日志输出

### 测试验证

1. **编译验证**：确保增强不破坏编译
2. **Fake模式测试**：验证无硬件时仍可运行
3. **I2C测试**（如有硬件）：
   - 调用 `wireless_charger_dump_registers()`
   - 查看寄存器值
   - 验证I2C通信
4. **功率计算测试**：验证计算逻辑合理

### 成功标准

- ✅ 编译通过
- ✅ 不破坏现有功能
- ✅ 调试接口可用
- ✅ 注释更清晰

---

## 阶段4：NFC功能配置

### 当前状态

**已实现**：
- ✅ 基础NFC驱动框架
- ✅ 消息设置接口
- ✅ Fake模式支持

**缺少**：
- ❌ 设备树NFC配置
- ❌ 实际NFC外设初始化
- ❌ NDEF消息格式

### 设计方案

#### 1. 保守实现策略

采用**研究优先、实现保守**的策略：

**步骤1：研究Zephyr NFC支持**

检查以下内容：
```bash
# 查找NFC相关配置
grep -r "CONFIG_NFC" $ZEPHYR_BASE/Kconfig*

# 查找NFC驱动
find $ZEPHYR_BASE/drivers -name "*nfc*"

# 查找NFC示例
find $ZEPHYR_BASE/samples -name "*nfc*"
```

**步骤2：设备树配置框架**

在 `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts` 中添加：

```dts
/ {
    nfc_pins {
        compatible = "nordic,nfc-pins";
        nfc1-gpios = <&gpio1 2 0>;  // P1.02
        nfc2-gpios = <&gpio1 3 0>;  // P1.03
    };
};

/* NFC peripheral (if supported by Zephyr) */
/* Uncomment when NFC support is confirmed
&nfc {
    status = "okay";
};
*/
```

**步骤3：条件编译**

在 `firmware/src/drivers/drv_nfc.c` 中：

```c
#ifdef CONFIG_NFC
    /* Use Zephyr NFC API */
    #include <zephyr/drivers/nfc/nfc.h>
    
    bool nfc_init(void) {
        const struct device *nfc_dev = DEVICE_DT_GET(DT_NODELABEL(nfc));
        if (!device_is_ready(nfc_dev)) {
            log_warn("[NFC] NFC device not ready, using fake mode");
            initialized = true;
            return true;
        }
        // Use Zephyr NFC API
    }
#else
    /* Fake mode or nrfx implementation */
    bool nfc_init(void) {
        log_warn("[NFC] NFC not supported by Zephyr, using fake mode");
        initialized = true;
        return true;
    }
#endif
```

**步骤4：NDEF消息框架（可选）**

如果时间允许，添加基础NDEF格式：

```c
/* Simple NDEF Text Record */
typedef struct {
    uint8_t header;        // MB=1, ME=1, CF=0, SR=1, IL=0, TNF=0x01
    uint8_t type_length;   // 1 (for "T")
    uint8_t payload_length;
    uint8_t type;          // 'T'
    uint8_t status;        // UTF-8, lang code length
    uint8_t lang[2];       // "en"
    uint8_t text[128];
} __packed ndef_text_t;

bool nfc_encode_text(const char *text, uint8_t *buffer, uint16_t *len);
```

#### 2. 配置prj.conf（如果支持）

```ini
# NFC support (uncomment if Zephyr supports nRF54L15 NFC)
# CONFIG_NFC=y
# CONFIG_NFC_PLATFORM_NRFX=y
# CONFIG_NFCT_NRFX=y
```

### 测试验证

1. **研究验证**：确认Zephyr是否支持nRF54L15 NFC
2. **编译验证**：确保fake模式编译通过
3. **设备树验证**：配置不破坏编译
4. **功能测试**（如果实现）：手机读取NFC标签

### 成功标准

- ✅ 研究完成，明确支持情况
- ✅ 设备树配置框架就绪
- ✅ Fake模式保持可用
- ✅ 如果支持，基础功能可用

### 风险和备选方案

**风险1**：Zephyr不支持nRF54L15 NFC
- **应对**：保持fake模式
- **备选**：使用nrfx库（需要更多时间）

**风险2**：NDEF格式复杂
- **应对**：只实现简单文本消息
- **备选**：等待硬件确认后再完善

---

## 总体架构

### 模块关系

```
main.c
├── drv_charger (GPIO)
│   └── 充电状态检测
├── drv_wireless_charger (I2C22)
│   └── 无线充电监控
├── drv_nfc (NFC外设)
│   └── NFC标签模拟
└── BLE Services
    ├── ble_service (核心)
    ├── ble_status_service (状态)
    └── ble_control_service (控制)
```

### 配置文件

```
firmware/
├── prj.conf (蓝牙、NFC配置)
├── CMakeLists.txt (源文件列表)
└── boards/
    └── cb23_nrf54l15/
        └── *.dts (GPIO、NFC配置)
```

---

## 实施计划

### 第1天

**上午**：
- [ ] 阶段1：充电管理GPIO配置
  - 修改设备树
  - 修改驱动代码
  - 编译测试

**下午**：
- [ ] 阶段2：蓝牙功能启用（第1步）
  - 启用最小配置
  - 编译测试
  - 解决编译错误

### 第2天

**上午**：
- [ ] 阶段2：蓝牙功能启用（第2步）
  - 启用GATT服务
  - 集成到main.c
  - 测试BLE连接

**下午**：
- [ ] 阶段3：无线充电驱动完善
  - 添加调试接口
  - 改进注释
  - 测试编译

### 第3天（可选）

**上午**：
- [ ] 阶段4：NFC功能配置
  - 研究Zephyr支持
  - 配置设备树

**下午**：
- [ ] 整体测试和文档
  - 功能测试
  - 更新文档
  - Git提交

---

## 验收标准

### 功能验收

- [ ] 充电管理可以读取GPIO状态
- [ ] 蓝牙可以广播和连接
- [ ] 无线充电调试接口可用
- [ ] NFC配置框架就绪

### 代码质量

- [ ] 编译成功，无错误无警告
- [ ] 代码规范统一
- [ ] 注释清晰完整
- [ ] 错误处理完善

### 文档完整性

- [ ] 设计文档完整
- [ ] 实现计划清晰
- [ ] 测试指南详细
- [ ] Git提交规范

---

## 风险管理

### 风险矩阵

| 风险 | 概率 | 影响 | 应对策略 |
|------|------|------|---------|
| nRF54L15蓝牙配置复杂 | 中 | 高 | 渐进式启用，查文档 |
| GPIO引脚不正确 | 低 | 中 | 保持fake模式备选 |
| NFC不支持 | 高 | 低 | 保持fake模式 |
| 时间不足 | 中 | 中 | 按优先级实施 |

### 应急预案

**如果蓝牙配置失败**：
- 保留基础广播功能
- 复杂服务后续完善

**如果GPIO配置失败**：
- 保持fake模式
- 等待硬件确认

**如果时间不足**：
- 优先完成P0功能
- P1和P2功能后续完善

---

## 成功标准

### 最低标准（P0）

- ✅ 充电管理GPIO配置完成
- ✅ 蓝牙基础功能可用
- ✅ 编译成功

### 理想标准（P0+P1）

- ✅ 充电管理完全可用
- ✅ 蓝牙服务完整
- ✅ 无线充电调试接口完善

### 完美标准（P0+P1+P2）

- ✅ 所有功能完成
- ✅ NFC配置就绪
- ✅ 文档完整

---

**设计状态**: ✅ 已完成  
**下一步**: 用户审查设计文档  
**实施**: 等待用户批准后开始

---

© 2026 ARCH BEAD. All rights reserved.
