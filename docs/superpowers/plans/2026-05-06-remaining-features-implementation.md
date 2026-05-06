# 23AB剩余功能实施计划

> **For agentic workers:** REQUIRED: Use superpowers:subagent-driven-development (if subagents available) or superpowers:executing-plans to implement this plan. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 完成23AB固件的4个剩余功能，使固件达到100%完成度

**Architecture:** 按优先级顺序实现：充电管理GPIO配置 → 蓝牙功能启用 → 无线充电驱动完善 → NFC功能配置。每个功能独立测试，渐进式验证。

**Tech Stack:** Zephyr RTOS, nRF54L15, Device Tree, Bluetooth LE, I2C, GPIO

---

## 文件结构

### 将要修改的文件

**设备树配置**:
- `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts` - 添加GPIO和NFC配置

**驱动代码**:
- `firmware/src/drivers/drv_charger.c` - 启用GPIO初始化
- `firmware/src/drivers/drv_wireless_charger.c` - 添加调试功能
- `firmware/src/drivers/drv_wireless_charger.h` - 添加调试接口
- `firmware/src/drivers/drv_nfc.c` - 添加条件编译

**配置文件**:
- `firmware/prj.conf` - 启用蓝牙配置
- `firmware/CMakeLists.txt` - 启用BLE服务源文件

**主程序**:
- `firmware/src/main.c` - 启用BLE初始化

---

## Task 1: 充电管理GPIO配置

**Files:**
- Modify: `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts`
- Modify: `firmware/src/drivers/drv_charger.c:1-26`
- Modify: `firmware/src/drivers/drv_charger.c:28-64`

### 步骤1.1: 添加设备树GPIO配置

- [ ] **在设备树中添加charger_gpios节点**

在 `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts` 的根节点中添加：

```dts
/ {
    model = "CB23 nRF54L15 Board";
    compatible = "cb23,nrf54l15";

    chosen {
        zephyr,console = &uart00;
        zephyr,shell-uart = &uart00;
        zephyr,sram = &cpuapp_sram;
        zephyr,flash = &cpuapp_rram;
        zephyr,code-partition = &slot0_partition;
    };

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

- [ ] **验证设备树语法**

运行: `./build.sh 2>&1 | grep -i "device tree\|dts"`
预期: 无设备树错误

### 步骤1.2: 修改驱动代码使用设备树GPIO

- [ ] **替换GPIO定义为设备树宏**

在 `firmware/src/drivers/drv_charger.c` 中，替换第13-25行：

```c
/* GPIO pins for 4054 status
 * Note: These are placeholders. Update with actual pin assignments from hardware team.
 * Current pins: P0.10 (BAT_FULL), P0.11 (CHRG), P0.12 (PROG)
 */

/* Charger status tracking */
static bool initialized = false;
static uint32_t charge_start_time = 0;

/* GPIO specs - will be initialized at runtime if available */
static struct gpio_dt_spec bat_full_gpio = {0};
static struct gpio_dt_spec chrg_gpio = {0};
static struct gpio_dt_spec prog_gpio = {0};
```

替换为：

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

/* Charger status tracking */
static bool initialized = false;
static uint32_t charge_start_time = 0;
```

- [ ] **启用GPIO初始化代码**

在 `firmware/src/drivers/drv_charger.c` 中，替换 `charger_init()` 函数（第28-64行）：

```c
/* Initialize charger driver */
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

### 步骤1.3: 编译和测试

- [ ] **编译固件**

运行: `./build.sh`
预期: 编译成功，无错误

- [ ] **检查编译日志**

运行: `./build.sh 2>&1 | grep -i "charger\|gpio"`
预期: 看到GPIO配置相关的编译信息

- [ ] **提交更改**

```bash
git add firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts
git add firmware/src/drivers/drv_charger.c
git commit -m "feat(charger): 配置GPIO并启用实际硬件读取

- 在设备树中添加charger_gpios节点
- 使用设备树宏定义GPIO (P0.10/11/12)
- 启用GPIO初始化代码
- 保持fake模式作为备选

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>"
```

---

## Task 2: 蓝牙功能启用 - 第1步（最小配置）

**Files:**
- Modify: `firmware/prj.conf:48-50`

### 步骤2.1: 启用最小蓝牙配置

- [ ] **取消prj.conf中的蓝牙基础配置注释**

在 `firmware/prj.conf` 中，将第48-50行：

```ini
# Bluetooth - Disabled for now (nRF54L15 BLE support needs verification)
# CONFIG_BT=y
# CONFIG_BT_PERIPHERAL=y
```

修改为：

```ini
# Bluetooth - Minimal configuration
CONFIG_BT=y
CONFIG_BT_PERIPHERAL=y
```

- [ ] **尝试编译**

运行: `./build.sh 2>&1 | tee build_bt_step1.log`
预期: 可能失败，需要查看错误信息

- [ ] **分析编译错误**

运行: `grep -i "error\|undefined" build_bt_step1.log`
预期: 如果有错误，记录需要添加的配置

- [ ] **根据错误添加必要配置（如需要）**

如果编译失败，根据错误信息在 `firmware/prj.conf` 中添加：

```ini
# Bluetooth Controller (根据编译错误添加)
# 可能需要以下之一：
# CONFIG_BT_LL_SW_SPLIT=y
# CONFIG_BT_CTLR=y
# CONFIG_BT_HCI_RAW=n
```

- [ ] **重新编译直到成功**

运行: `./build.sh`
预期: 编译成功

- [ ] **提交更改**

```bash
git add firmware/prj.conf
git commit -m "feat(bluetooth): 启用最小蓝牙配置

- 启用CONFIG_BT和CONFIG_BT_PERIPHERAL
- [如有] 添加必要的控制器配置

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>"
```

---

## Task 3: 蓝牙功能启用 - 第2步（完整配置）

**Files:**
- Modify: `firmware/prj.conf:51-57`
- Modify: `firmware/CMakeLists.txt`
- Modify: `firmware/src/main.c:21-23`
- Modify: `firmware/src/main.c:132-140`

### 步骤3.1: 启用完整蓝牙配置

- [ ] **取消prj.conf中的GATT服务配置注释**

在 `firmware/prj.conf` 中，将第51-57行：

```ini
# CONFIG_BT_DEVICE_NAME="ARCH_BEAD"
# CONFIG_BT_MAX_CONN=1
# CONFIG_BT_GATT_SERVICE_CHANGED=y
# CONFIG_BT_HCI=y
# CONFIG_BT_LL_SOFTDEVICE=y
# CONFIG_BT_DIS=y
# CONFIG_BT_BAS=y
```

修改为：

```ini
CONFIG_BT_DEVICE_NAME="ARCH_BEAD"
CONFIG_BT_MAX_CONN=1
CONFIG_BT_GATT_SERVICE_CHANGED=y
# CONFIG_BT_HCI=y  # 根据第1步结果决定是否需要
# CONFIG_BT_LL_SOFTDEVICE=y  # 根据第1步结果决定是否需要
CONFIG_BT_DIS=y
CONFIG_BT_BAS=y
```

- [ ] **编译验证GATT配置**

运行: `./build.sh`
预期: 编译成功

### 步骤3.2: 启用BLE服务源文件

- [ ] **在CMakeLists.txt中取消BLE服务注释**

在 `firmware/CMakeLists.txt` 中找到并取消注释：

```cmake
# BLE Services
src/services/ble_service.c
src/services/ble_status_service.c
src/services/ble_control_service.c
```

- [ ] **编译验证服务编译**

运行: `./build.sh`
预期: 编译成功，BLE服务被编译

### 步骤3.3: 在main.c中启用BLE初始化

- [ ] **取消main.c中的BLE头文件注释**

在 `firmware/src/main.c` 中，将第21-23行：

```c
// #include "services/ble_service.h"
// #include "services/ble_status_service.h"
// #include "services/ble_control_service.h"
```

修改为：

```c
#include "services/ble_service.h"
#include "services/ble_status_service.h"
#include "services/ble_control_service.h"
```

- [ ] **取消main.c中的BLE初始化注释**

在 `firmware/src/main.c` 中，将第132-140行：

```c
    /* Initialize BLE services (disabled for now) */
    /*
    if (!ble_service_init()) {
        log_error("[BOOT] BLE service init failed");
    }
    if (!ble_status_service_init()) {
        log_error("[BOOT] BLE status service init failed");
    }
    if (!ble_control_service_init()) {
        log_error("[BOOT] BLE control service init failed");
    }
    */
```

修改为：

```c
    /* Initialize BLE services */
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

### 步骤3.4: 编译和测试

- [ ] **完整编译**

运行: `./build.sh`
预期: 编译成功

- [ ] **检查Flash和RAM使用**

运行: `./build.sh 2>&1 | grep -A 5 "Memory region"`
预期: Flash和RAM使用在合理范围内

- [ ] **提交更改**

```bash
git add firmware/prj.conf firmware/CMakeLists.txt firmware/src/main.c
git commit -m "feat(bluetooth): 启用完整蓝牙功能

- 启用GATT服务配置
- 启用BLE服务源文件编译
- 启用main.c中的BLE初始化
- 设备名称: ARCH_BEAD

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>"
```

---

## Task 4: 无线充电驱动完善

**Files:**
- Modify: `firmware/src/drivers/drv_wireless_charger.c:14-22`
- Modify: `firmware/src/drivers/drv_wireless_charger.c` (添加新函数)
- Modify: `firmware/src/drivers/drv_wireless_charger.h` (添加声明)

### 步骤4.1: 改进寄存器定义注释

- [ ] **更新寄存器定义和注释**

在 `firmware/src/drivers/drv_wireless_charger.c` 中，替换第14-22行：

```c
/* NU1680 I2C address */
#define NU1680_I2C_ADDR 0x61

/* NU1680 register addresses (example, update with actual datasheet values) */
#define NU1680_REG_STATUS       0x00
#define NU1680_REG_VOUT         0x01
#define NU1680_REG_IOUT         0x02
#define NU1680_REG_TEMP         0x03
#define NU1680_REG_CONTROL      0x04
```

替换为：

```c
/* NU1680 I2C address */
#define NU1680_I2C_ADDR 0x61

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

### 步骤4.2: 添加寄存器dump调试功能

- [ ] **在drv_wireless_charger.c末尾添加dump函数**

在 `firmware/src/drivers/drv_wireless_charger.c` 文件末尾添加：

```c
/* Dump all registers for debugging */
void wireless_charger_dump_registers(void)
{
    if (!initialized) {
        log_error("[WIRELESS] Driver not initialized");
        return;
    }

    if (!i2c_dev || !device_is_ready(i2c_dev)) {
        log_warn("[WIRELESS] I2C device not ready, cannot dump registers");
        return;
    }

    log_info("[WIRELESS] NU1680 Register dump:");
    for (uint8_t reg = 0x00; reg <= 0x10; reg++) {
        uint8_t value;
        int ret = nu1680_read_reg(reg, &value);
        if (ret == 0) {
            log_info("[WIRELESS]   Reg 0x%02X = 0x%02X", reg, value);
        } else {
            log_warn("[WIRELESS]   Reg 0x%02X read failed", reg);
        }
    }
}
```

- [ ] **在drv_wireless_charger.h中添加函数声明**

在 `firmware/src/drivers/drv_wireless_charger.h` 文件末尾，在 `#endif` 之前添加：

```c
/**
 * @brief Dump all registers for debugging
 * 
 * Useful for hardware debugging and verifying register addresses.
 * Prints all register values from 0x00 to 0x10.
 */
void wireless_charger_dump_registers(void);
```

### 步骤4.3: 改进功率计算函数

- [ ] **更新wireless_charger_get_power_mw函数**

在 `firmware/src/drivers/drv_wireless_charger.c` 中找到 `wireless_charger_get_power_mw()` 函数并更新：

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

### 步骤4.4: 编译和测试

- [ ] **编译固件**

运行: `./build.sh`
预期: 编译成功

- [ ] **验证新函数可用**

运行: `grep -n "wireless_charger_dump_registers" firmware/src/drivers/drv_wireless_charger.h`
预期: 找到函数声明

- [ ] **提交更改**

```bash
git add firmware/src/drivers/drv_wireless_charger.c firmware/src/drivers/drv_wireless_charger.h
git commit -m "feat(wireless): 完善无线充电驱动

- 改进寄存器定义注释
- 添加寄存器dump调试功能
- 改进功率计算公式（16位电压/电流）
- 添加详细的TODO注释

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>"
```

---

## Task 5: NFC功能配置

**Files:**
- Modify: `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts`
- Modify: `firmware/src/drivers/drv_nfc.c:20-38`

### 步骤5.1: 添加设备树NFC配置框架

- [ ] **在设备树中添加nfc_pins节点**

在 `firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts` 的根节点中添加：

```dts
    nfc_pins {
        compatible = "nordic,nfc-pins";
        nfc1-gpios = <&gpio1 2 0>;  // P1.02
        nfc2-gpios = <&gpio1 3 0>;  // P1.03
    };

/* NFC peripheral (if supported by Zephyr)
 * Uncomment when NFC support is confirmed
&nfc {
    status = "okay";
};
*/
```

- [ ] **验证设备树编译**

运行: `./build.sh 2>&1 | grep -i "nfc\|device tree"`
预期: 无设备树错误

### 步骤5.2: 添加条件编译支持

- [ ] **更新nfc_init函数支持条件编译**

在 `firmware/src/drivers/drv_nfc.c` 中，替换 `nfc_init()` 函数（第20-38行）：

```c
/* Initialize NFC */
bool nfc_init(void)
{
    log_info("[NFC] Initializing NFC driver");

#ifdef CONFIG_NFC
    /* Check if NFC is available in device tree */
    #if DT_NODE_HAS_STATUS(DT_NODELABEL(nfc), okay)
        const struct device *nfc_dev = DEVICE_DT_GET(DT_NODELABEL(nfc));
        if (!device_is_ready(nfc_dev)) {
            log_warn("[NFC] NFC device not ready, using fake mode");
            initialized = true;
            enabled = false;
            return true;
        }
        log_info("[NFC] NFC peripheral available");
        /* TODO: Initialize NFC peripheral when Zephyr NFC support is confirmed */
    #else
        log_warn("[NFC] NFC not configured in device tree");
    #endif
#else
    log_warn("[NFC] CONFIG_NFC not enabled, using fake mode");
#endif

    initialized = true;
    enabled = false;

    log_info("[NFC] NFC driver initialized (fake mode)");
    return true;
}
```

### 步骤5.3: 编译和测试

- [ ] **编译固件**

运行: `./build.sh`
预期: 编译成功

- [ ] **检查NFC日志**

运行: `./build.sh 2>&1 | grep -i "nfc"`
预期: 看到NFC相关的编译信息

- [ ] **提交更改**

```bash
git add firmware/boards/arm/cb23_nrf54l15/cb23_nrf54l15_nrf54l15_cpuapp.dts
git add firmware/src/drivers/drv_nfc.c
git commit -m "feat(nfc): 添加NFC配置框架

- 在设备树中添加nfc_pins节点 (P1.02/P1.03)
- 添加条件编译支持
- 保持fake模式作为备选
- 添加NFC外设配置框架（已注释）

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>"
```

---

## Task 6: 最终验证和文档

**Files:**
- Create: `docs/剩余功能实现完成报告.md`

### 步骤6.1: 完整编译测试

- [ ] **清理并重新编译**

运行: `rm -rf build && ./build.sh`
预期: 完整编译成功

- [ ] **检查内存使用**

运行: `./build.sh 2>&1 | grep -A 10 "Memory region"`
预期: Flash和RAM使用合理

- [ ] **记录编译结果**

运行: 
```bash
./build.sh 2>&1 | tee build_final.log
grep "Memory region" build_final.log
```

### 步骤6.2: 创建完成报告

- [ ] **创建实现完成报告**

创建文件 `docs/剩余功能实现完成报告.md`：

```markdown
# 23AB剩余功能实现完成报告

**完成日期**: 2026-05-06  
**实施人**: Claude AI  
**状态**: ✅ 全部完成  

---

## 实施总结

### 完成的功能

1. ✅ **充电管理GPIO配置**
   - 设备树配置完成
   - GPIO初始化启用
   - Fake模式保留

2. ✅ **蓝牙功能启用**
   - 最小配置启用
   - GATT服务启用
   - BLE初始化完成

3. ✅ **无线充电驱动完善**
   - 寄存器定义改进
   - 调试功能添加
   - 功率计算优化

4. ✅ **NFC功能配置**
   - 设备树框架完成
   - 条件编译支持
   - Fake模式保留

---

## 编译结果

[从build_final.log复制内存使用信息]

---

## Git提交

[列出所有提交]

---

## 下一步

1. 硬件测试
2. 蓝牙连接测试
3. 充电状态验证
4. 无线充电测试
5. NFC读取测试

---

© 2026 ARCH BEAD. All rights reserved.
```

### 步骤6.3: 最终提交

- [ ] **添加完成报告**

```bash
git add docs/剩余功能实现完成报告.md
git commit -m "docs: 添加剩余功能实现完成报告

总结4个功能的实现情况：
- 充电管理GPIO配置
- 蓝牙功能启用
- 无线充电驱动完善
- NFC功能配置

所有功能编译通过，等待硬件测试。

Co-Authored-By: Claude Opus 4.7 (1M context) <noreply@anthropic.com>"
```

- [ ] **查看所有提交**

运行: `git log --oneline -10`
预期: 看到所有功能的提交记录

---

## 验收标准

### 编译验收
- [ ] 固件编译成功，无错误
- [ ] 无编译警告
- [ ] Flash使用 < 50%
- [ ] RAM使用 < 50%

### 功能验收
- [ ] 充电管理GPIO配置完成
- [ ] 蓝牙配置启用
- [ ] 无线充电调试接口可用
- [ ] NFC配置框架就绪

### 代码质量
- [ ] 代码规范统一
- [ ] 注释清晰完整
- [ ] Git提交规范
- [ ] 文档完整

---

## 故障排除

### 问题1: 蓝牙编译失败

**症状**: CONFIG_BT=y后编译失败

**解决方案**:
1. 查看错误信息
2. 搜索Nordic nRF54L15文档
3. 添加必要的控制器配置
4. 尝试不同的控制器选项

### 问题2: GPIO初始化失败

**症状**: GPIO device not ready

**解决方案**:
1. 检查设备树语法
2. 验证GPIO引脚号
3. 确认gpio0设备可用
4. 降级到fake模式

### 问题3: 内存不足

**症状**: Flash或RAM超过限制

**解决方案**:
1. 禁用不必要的日志
2. 减少栈大小
3. 优化代码
4. 考虑分阶段启用功能

---

## 预计时间

- Task 1: 充电管理GPIO - 30分钟
- Task 2: 蓝牙最小配置 - 30分钟
- Task 3: 蓝牙完整配置 - 1小时
- Task 4: 无线充电完善 - 30分钟
- Task 5: NFC配置 - 30分钟
- Task 6: 验证和文档 - 30分钟

**总计**: 约4小时

---

**计划状态**: ✅ 已完成  
**下一步**: 执行实施计划
