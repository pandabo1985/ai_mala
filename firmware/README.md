# 23AB 固件

这是 23AB_02 板卡在 Nordic nRF54L15 上运行的智能灵珠固件工程，基于 nRF Connect SDK 和 Zephyr RTOS。

## 硬件概览

- MCU: Nordic nRF54L15
- IMU: BMI1720，挂在 `I2C_0`
- 电量计: LP6248，挂在 `I2C_1`
- 麦克风: MSM261，使用 PDM
- LED: 单线数字 RGB LED，控制脚为 `P1.12`
- NFC: nRF54L15 内置 NFCT，天线脚为 `P1.02 / P1.03`
- 日志: 当前审核通过的板级定义仅使用 RTT，不使用 UART console

## 构建

推荐使用仓库自带的构建脚本，这样 Zephyr 环境变量会保持一致：

```bash
./build.sh
```

当你修改了 DTS、Kconfig、board 文件或怀疑缓存污染时，使用完整重建：

```bash
./build.sh --pristine
```

如果需要详细构建日志：

```bash
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware -v
```

## 烧录

优先尝试：

```bash
west flash -d build
```

如果本地 `west` 只识别应用构建目录，则使用：

```bash
west flash -d build/firmware
```

## 日志

当前板卡的 bring-up 日志走 RTT，因为 `P1.12` 被用于 LED DIN，UART console 被明确禁用。

```bash
JLinkRTTViewer
# 或
JLinkRTTClient
```

如果本机命令行里找不到 `JLinkRTTViewer`，也可以直接打开：

```bash
open /Applications/SEGGER/JLink_V924a/JLinkRTTViewer.app
```

## 测试

### 静态检查

```bash
python3 firmware/tests/static/test_non_lp6248_bringup_readiness.py
python3 firmware/tests/static/test_23ab_pinmap.py
python3 firmware/tests/static/test_23ab_docs_consistency.py
```

### 主机单元测试

仓库中包含以下 `native_sim` 单测目录：

- `firmware/tests/unit/rms_service`
- `firmware/tests/unit/motion_service`
- `firmware/tests/unit/app_state_machine`

示例命令：

```bash
west build -b native_sim firmware/tests/unit/rms_service -t run
```

说明：当前 Zephyr 的 `native_sim` 依赖 POSIX 架构，在这台 macOS 环境上不能直接运行。请在 Linux、CI 或 Linux VM/container 中运行 host unit tests。

## 首轮上板联调

完整联调步骤见：

- `docs/hardware/23AB_02_BRINGUP_DEBUG_GUIDE.html`
- `docs/hardware/23AB_02_INTEGRATION_TEST_PLAN.html`

### 联调前准备

- 23AB_02 目标板
- J-Link 或兼容 SWD 调试器
- 稳定供电
- RTT 查看工具
- 可选：带 nRF Connect 的手机，用于 BLE / NFC 验证

### 基本流程

1. 构建固件：
   ```bash
   ./build.sh --pristine
   ```
2. 烧录固件：
   ```bash
   west flash -d build
   ```
3. 打开 RTT 并保存 boot log。
4. 确认能看到 `[TEST]` 自检日志。
5. 再检查 BLE、NFC、IMU、PDM 和 app 状态机初始化日志。

### 当前自检实际覆盖范围

当前 `board_self_test_run()` 已覆盖以下非 LP6248 bring-up 探测：

- `led_init()` / `led_off()`
- `imu_init()` 和 chip ID 读取
- `mic_init()`
- `nfc_init()`
- `charger_init()`
- `wireless_charger_init()`
- `fuel_gauge_init()` 会尝试执行，但 LP6248 失败是 non-fatal

典型日志如下：

```text
[TEST] Starting board self-test...
[TEST] led init issued (verify P1.12 DIN on hardware)
[TEST] imu chip id: 0x1B
[TEST] imu pass
[TEST] mic pass
[TEST] nfc pass
[TEST] charger pass
[TEST] wireless pass
[TEST] fuel gauge pass
[TEST] Board self-test probes complete
```

如果 LP6248 尚未打通，也可能看到：

```text
[TEST] fuel gauge not detected (check I2C_1 P1.08/P1.07) - non-fatal
```

### 当前启动失败行为

默认 bring-up 模式下：

- 自检失败会记录 warning，但继续启动，便于并行排查其他模块
- app 初始化失败也会记录 warning，并继续保留非 app 状态机部分的 bring-up 能力

如果启用了 `CONFIG_BRINGUP_STRICT_BOOT`，行为会变严格：

- 自检失败进入 safe mode，并红灯闪烁
- app 初始化失败触发重启

### 运行时值得重点观察的日志

```text
[BOOT] Initializing BLE services
[BOOT] BMI1720 chip ID: 0x1B
[MAIN] Battery: ...
[MAIN] Charger: not charging, Wireless: inactive
[APP] State machine init ok
```

## 架构分层

- `src/main.c`：启动入口、外设初始化、主循环
- `src/board/`：板级元数据、日志与引脚假设
- `src/drivers/`：底层外设驱动封装
- `src/services/`：BLE、audio、light、motion、export、RMS 等运行时服务
- `src/app/`：board self-test 和应用状态机

## 当前模块成熟度

### 已稳定接入主工程

- nRF54L15 板级定义、引脚映射、RTT 日志路径
- BLE 源码会在 `CONFIG_BLE_ENABLED=y` 时进入主构建
- NFC Type 2 Tag 路径已接入主固件
- 单线 LED、PDM、BMI1720、app 状态机主流程均已纳入当前源码树

### 已达到真机联调准入

- BMI1720 初始化与 chip ID 读取路径
- PDM 麦克风初始化路径
- BLE 广播 / GATT 路径
- NFC 设备信息发布路径
- RMS 与 LED 联动、录音状态链路

### 已知缺口

- LP6248 驱动寄存器表和换算公式仍需官方数据手册确认
- 4054 充电状态脚在 23AB_02 V2 上未连接到 MCU
- NU1680 状态 / 控制 I2C 在当前 DTS 中为 disabled
- `firmware/tests/hil/` 目前仍是手工流程基线，不是自动化 HIL

## 当前限制

- LP6248 数值在寄存器语义未确认前不能作为生产可信数据
- 当前板 revision 下没有无线充遥测能力
- 4054 的充电状态日志属于 facade / fallback，不等于真实硬件可观测状态
- `native_sim` host 单测需要 Linux 环境

## 相关文档

- `docs/hardware/23AB_02_circuit_analysis.md`
- `docs/hardware/23AB_02_PIN_MAPPING_GUIDE.md`
- `docs/hardware/23AB_02_BRINGUP_DEBUG_GUIDE.html`
- `docs/hardware/23AB_02_INTEGRATION_TEST_PLAN.html`
- `docs/功能完成情况Review_2026-05-18.md`
- `firmware/tests/hil/README.md`
