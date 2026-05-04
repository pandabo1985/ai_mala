# ARCH BEAD (AI智能灵珠) 项目索引

**项目版本**: V2.0  
**最后更新**: 2026-05-03  
**项目状态**: nRF54L15 平台移植完成，固件编译成功  

---

## 📋 项目概览

### 项目定义

ARCH BEAD 是一款基于 AI 的智能可穿戴设备，采用创新的"双因子意图判定"交互方式（触摸+旋转45°），通过端侧信号处理和云端 AI 能力，为用户提供情感共鸣和智能对话体验。

**核心特点**:
- 🎯 **极致微型化**: Φ12mm × 15mm，重量仅 3.5g
- 🔮 **五行光语**: 金木水火土视觉语言系统
- 🎵 **RMS共振**: <100ms 延迟的实时音频反馈
- 🧠 **云端AI**: Whisper + RAG + GPT-4o 完整链路
- 🔋 **长续航**: 7-10天续航，IPX4防护

### 技术架构

```
┌─────────────────────────────────────────────────────────┐
│                    云端层 (Cloud)                        │
│  Whisper转录 → RAG检索 → GPT-4o生成 → 账户/订阅系统    │
└─────────────────────────────────────────────────────────┘
                          ↕ HTTPS/REST API
┌─────────────────────────────────────────────────────────┐
│                    应用层 (App)                          │
│  数字孪生渲染 → BLE管理 → 音频上传 → 参数配置          │
└─────────────────────────────────────────────────────────┘
                          ↕ BLE 5.0 (GATT)
┌─────────────────────────────────────────────────────────┐
│                    端侧层 (Device/Firmware)              │
│  触摸检测 → IMU角度 → 录音控制 → RMS能量 → 光效引擎    │
└─────────────────────────────────────────────────────────┘
```

---

## 🗂️ 项目结构

### 目录树

```
ai_mala/
├── README.md                    # 项目总览
├── PROJECT_INDEX.md             # 本文档 - 项目索引
├── CLAUDE.md                    # Claude AI 协作配置
│
├── docs/                        # 文档目录
│   ├── reference/               # 参考文档（20+ 份技术文档）
│   │   ├── 00_文档总索引.md
│   │   ├── 01_开发者技术文档.md
│   │   ├── 02_产品白皮书.md
│   │   ├── 03_固件开发工具使用指南.md
│   │   ├── 04_技术文档汇总.md
│   │   └── 05_详细技术文档.md
│   │
│   ├── code-review-fa28322.md   # 代码审查报告
│   ├── nrf54l15-migration-status.md
│   ├── nrf54l15-app-fixes.md
│   ├── nrf54l15-build-success-report.md
│   └── nrf54l15-flash-readiness-check.md
│
├── firmware/                    # 固件源代码
│   ├── CMakeLists.txt           # 构建配置
│   ├── prj.conf                 # Kconfig 配置
│   ├── Kconfig                  # Kconfig 定义
│   ├── README.md                # 固件说明
│   │
│   ├── boards/                  # 板级支持包
│   │   └── arm/
│   │       ├── 23ab_nrf52840/   # nRF52840 板子配置
│   │       └── cb23_nrf54l15/   # nRF54L15 板子配置 (当前)
│   │
│   ├── src/                     # 源代码
│   │   ├── main.c               # 程序入口
│   │   │
│   │   ├── board/               # 板级配置
│   │   │   ├── board_config.h
│   │   │   └── board_config.c
│   │   │
│   │   ├── drivers/             # 硬件驱动层
│   │   │   ├── drv_log.{h,c}           # 日志驱动
│   │   │   ├── drv_led_strip.{h,c}     # LED Strip (WS2812)
│   │   │   ├── drv_bmi1720.{h,c}       # IMU 传感器
│   │   │   ├── drv_pdm_mic.{h,c}       # PDM 麦克风
│   │   │   └── drv_fuel_gauge.{h,c}    # 电量计
│   │   │
│   │   ├── services/            # 服务层
│   │   │   ├── light_service.{h,c}     # 光效服务
│   │   │   ├── rms_service.{h,c}       # RMS 能量计算
│   │   │   ├── motion_service.{h,c}    # 运动检测
│   │   │   ├── audio_service.{h,c}     # 音频录制
│   │   │   └── export_service.{h,c}    # 数据导出
│   │   │
│   │   └── app/                 # 应用层
│   │       ├── app_state_machine.{h,c} # 状态机
│   │       └── board_self_test.{h,c}   # 硬件自检
│   │
│   ├── tests/                   # 测试代码
│   │   └── unit/
│   │       ├── rms_service/
│   │       ├── motion_service/
│   │       └── app_state_machine/
│   │
│   └── build/                   # 编译输出
│       ├── zephyr.hex           # HEX 烧录文件 (94 KB)
│       ├── zephyr.elf           # ELF 可执行文件 (970 KB)
│       └── zephyr.bin           # BIN 二进制文件 (34 KB)
│
└── sources/                     # 原始资料
    └── pdfs/                    # 20份 PDF 技术文档 (63MB)
```

---

## 🎯 硬件平台

### 当前平台: nRF54L15

| 组件 | 型号 | 接口 | 状态 |
|------|------|------|------|
| **主控** | nRF54L15 (ARM Cortex-M33) | - | ✅ 已移植 |
| **IMU** | BMI1720 | I2C | ✅ 驱动就绪 |
| **电量计** | LP6248 | I2C | ✅ 驱动就绪 |
| **麦克风** | MSM261 | PDM | ⚠️ FAKE 模式 |
| **LED** | WS2812 | 单总线 RGB | ❌ 硬件冲突 |

**内存使用**:
- Flash: 34 KB / 1428 KB (2.35%)
- RAM: 12 KB / 188 KB (6.24%)

### 原型平台: nRF52840

| 组件 | 型号 | 接口 | 状态 |
|------|------|------|------|
| **主控** | nRF52840 (ARM Cortex-M4F) | - | ✅ 原型验证 |
| **IMU** | BMI270 | I2C/SPI | ✅ 已验证 |
| **麦克风** | Knowles/Goertek PDM | PDM | ✅ 已验证 |
| **LED** | 5x RGB LED | PWM | ✅ 已验证 |
| **电池** | CP0415 (32mAh) | - | ✅ 已验证 |

---

## 🏗️ 固件架构

### 分层设计

```
┌─────────────────────────────────────────────────────────┐
│                    应用层 (App)                          │
│  ┌──────────────────────────────────────────────────┐   │
│  │  app_state_machine.c - 五状态状态机              │   │
│  │  • IDLE → CONFIRM_WINDOW → RECORDING             │   │
│  │  • FINISHING → EXPORT → IDLE                     │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  board_self_test.c - 硬件自检                    │   │
│  └──────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────┘
                          ↓ 调用
┌─────────────────────────────────────────────────────────┐
│                    服务层 (Services)                     │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐  │
│  │ light_service│  │ audio_service│  │ rms_service  │  │
│  │ 光效控制     │  │ 音频录制     │  │ RMS能量计算  │  │
│  └──────────────┘  └──────────────┘  └──────────────┘  │
│  ┌──────────────┐  ┌──────────────┐                    │
│  │motion_service│  │export_service│                    │
│  │ 运动检测     │  │ 数据导出     │                    │
│  └──────────────┘  └──────────────┘                    │
└─────────────────────────────────────────────────────────┘
                          ↓ 调用
┌─────────────────────────────────────────────────────────┐
│                    驱动层 (Drivers)                      │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐  │
│  │ drv_led_strip│  │ drv_bmi1720  │  │ drv_pdm_mic  │  │
│  │ WS2812驱动   │  │ IMU驱动      │  │ 麦克风驱动   │  │
│  └──────────────┘  └──────────────┘  └──────────────┘  │
│  ┌──────────────┐  ┌──────────────┐                    │
│  │drv_fuel_gauge│  │ drv_log      │                    │
│  │ 电量计驱动   │  │ 日志驱动     │                    │
│  └──────────────┘  └──────────────┘                    │
└─────────────────────────────────────────────────────────┘
                          ↓ 调用
┌─────────────────────────────────────────────────────────┐
│                 Zephyr RTOS + nRF SDK                    │
│  I2C, SPI, PWM, PDM, BLE, GPIO, Timer, Power Management │
└─────────────────────────────────────────────────────────┘
```

### 核心状态机

```
                    ┌──────────┐
                    │   IDLE   │ 等待双击触摸
                    └─────┬────┘
                          │ 检测到双击
                          ↓
                 ┌────────────────┐
                 │ CONFIRM_WINDOW │ 等待旋转45°
                 └────┬───────┬───┘
                      │       │ 超时3秒
                      │       └─────────┐
                      │ 旋转45°         │
                      ↓                 ↓
                 ┌──────────┐      ┌──────────┐
                 │RECORDING │      │   IDLE   │
                 │录音+RMS  │      └──────────┘
                 └─────┬────┘
                       │ 10秒或手动停止
                       ↓
                 ┌──────────┐
                 │FINISHING │ 淡出效果
                 └─────┬────┘
                       │ 淡出完成
                       ↓
                 ┌──────────┐
                 │  EXPORT  │ 导出数据
                 └─────┬────┘
                       │ 导出完成
                       ↓
                 ┌──────────┐
                 │   IDLE   │
                 └──────────┘
```

---

## 📚 文档体系

### 核心文档 (5份)

| 文档 | 大小 | 目标受众 | 主要内容 |
|------|------|---------|---------|
| [00_文档总索引](./docs/reference/00_文档总索引.md) | 10KB | 所有人 | 文档导航与使用指南 |
| [01_开发者技术文档](./docs/reference/01_开发者技术文档.md) | 35KB | 工程师 | 硬件规格、固件开发、算法实现 |
| [02_产品白皮书](./docs/reference/02_产品白皮书.md) | 14KB | 投资人/合作伙伴 | 商业模式、市场分析、融资计划 |
| [03_固件开发工具使用指南](./docs/reference/03_固件开发工具使用指南.md) | 17KB | 固件工程师 | 工具链安装、编译调试、测试 |
| [05_详细技术文档](./docs/reference/05_详细技术文档.md) | 16KB | 技术人员 | 完整技术细节、指标汇总 |

### 开发文档 (5份)

| 文档 | 内容 | 状态 |
|------|------|------|
| [nrf54l15-migration-status](./docs/nrf54l15-migration-status.md) | 平台迁移状态 | ✅ 完成 |
| [nrf54l15-app-fixes](./docs/nrf54l15-app-fixes.md) | 应用层修复记录 | ✅ 完成 |
| [nrf54l15-build-success-report](./docs/nrf54l15-build-success-report.md) | 编译成功报告 | ✅ 完成 |
| [nrf54l15-flash-readiness-check](./docs/nrf54l15-flash-readiness-check.md) | 烧录准备检查 | ⏳ 待执行 |
| [code-review-fa28322](./docs/code-review-fa28322.md) | 代码审查报告 | ✅ 完成 |

---

## 🔑 核心技术

### 1. 双因子意图判定

**触发条件**: 触摸 + 旋转45°

**实现**:
- 触摸检测: 电容触摸传感器
- 角度判定: BMI270 IMU 积分计算
- 误触率: <0.1%

**代码位置**: `firmware/src/app/app_state_machine.c:36-45`

### 2. RMS实时共振算法

**功能**: 实时音频能量计算，驱动LED亮度

**性能指标**:
- 延迟: <100ms
- 采样率: 8 kHz
- 帧大小: 400 samples (50ms)

**代码位置**: `firmware/src/services/rms_service.c`

### 3. 五行光语系统

**光效模式**:
- `LIGHT_OFF`: LED 关闭
- `LIGHT_BREATH`: 呼吸效果（正弦波）
- `LIGHT_FLASH_WHITE`: 白色闪烁
- `LIGHT_RMS_RESONANCE`: RMS 驱动亮度
- `LIGHT_FINISH_FADE`: 淡出效果

**代码位置**: `firmware/src/services/light_service.c`

### 4. 音频录制服务

**规格**:
- 采样率: 8 kHz
- 格式: 16-bit mono PCM
- 帧大小: 400 samples (50ms)
- 最大时长: 10 秒 (200 帧)

**代码位置**: `firmware/src/services/audio_service.c`

---

## 🚀 快速开始

### 环境要求

- **操作系统**: macOS / Linux / Windows
- **SDK**: nRF Connect SDK v2.8.0+
- **工具链**: ARM GCC 15.2.0+
- **调试器**: J-Link / nRF52840 DK

### 编译固件

```bash
# 1. 进入固件目录
cd firmware/

# 2. 编译 nRF54L15 固件
west build -b cb23_nrf54l15_nrf54l15_cpuapp

# 3. 查看编译结果
ls -lh build/zephyr/zephyr.hex
```

### 烧录固件

```bash
# 方法 1: 使用 west flash
west flash

# 方法 2: 使用 nrfjprog
nrfjprog -f nrf54l15 --eraseall
nrfjprog -f nrf54l15 --program build/zephyr.hex --verify
nrfjprog -f nrf54l15 --reset
```

### 查看日志

```bash
# 使用 J-Link RTT
JLinkRTTClient

# 或使用串口
screen /dev/tty.usbserial-* 115200
```

---

## 🧪 测试

### 单元测试

```bash
# 测试 RMS 服务
west build -b native_sim firmware/tests/unit/rms_service -t run

# 测试运动服务
west build -b native_sim firmware/tests/unit/motion_service -t run

# 测试状态机
west build -b native_sim firmware/tests/unit/app_state_machine -t run
```

### 硬件自检

固件启动时自动运行硬件自检：

```
[BOOT] 23AB firmware start
[BOOT] board init ok
[TEST] Starting board self-test...
[TEST] mic pass
[TEST] fuel_gauge pass
[TEST] Board self-test PASSED
[BOOT] app init ok
```

---

## 📊 项目状态

### 已完成 ✅

- [x] nRF52840 原型验证
- [x] nRF54L15 平台移植
- [x] 固件编译成功
- [x] 核心算法实现（RMS、运动检测、光效）
- [x] 状态机设计
- [x] 单元测试框架
- [x] 技术文档体系

### 进行中 🔄

- [ ] 硬件烧录测试
- [ ] DMIC 真实驱动适配
- [ ] LED Strip 硬件冲突解决
- [ ] BLE GATT 服务实现

### 待开始 ⏳

- [ ] 云端 API 集成
- [ ] 移动应用开发
- [ ] OTA 固件升级
- [ ] 功耗优化
- [ ] 生产测试工具

---

## 🔧 开发指南

### 按角色选择文档

**👨‍💻 固件工程师**:
1. 阅读 [03_固件开发工具使用指南](./docs/reference/03_固件开发工具使用指南.md)
2. 参考 [01_开发者技术文档](./docs/reference/01_开发者技术文档.md)
3. 查看 [firmware/README.md](./firmware/README.md)

**📱 应用开发工程师**:
1. 阅读 [01_开发者技术文档](./docs/reference/01_开发者技术文档.md) (BLE协议章节)
2. 参考 [05_详细技术文档](./docs/reference/05_详细技术文档.md)

**🔧 硬件工程师**:
1. 阅读 [01_开发者技术文档](./docs/reference/01_开发者技术文档.md) (硬件规格章节)
2. 参考 [05_详细技术文档](./docs/reference/05_详细技术文档.md) (Donut-Core架构)

**💼 产品经理**:
1. 阅读 [02_产品白皮书](./docs/reference/02_产品白皮书.md)
2. 参考 [05_详细技术文档](./docs/reference/05_详细技术文档.md) (产品定义)

### 代码贡献流程

1. **创建功能分支**
   ```bash
   git checkout -b feature/your-feature-name
   ```

2. **开发与测试**
   - 编写代码
   - 运行单元测试
   - 编译验证

3. **提交代码**
   ```bash
   git add .
   git commit -m "feat: 添加新功能描述"
   ```

4. **代码审查**
   - 创建 Pull Request
   - 等待审查反馈
   - 修改并更新

5. **合并到主分支**
   ```bash
   git checkout main
   git merge feature/your-feature-name
   ```

---

## ⚠️ 已知限制

### 硬件限制

1. **UART/SPI/TWI 共享**: nRF54L15 的 UART00/SPI00/TWI00 共享同一个硬件实例，只能启用一个
2. **LED Strip 冲突**: 当前 SPI00 与 UART00 冲突，LED Strip 暂时禁用
3. **DMIC 驱动**: 使用 FAKE 模式，需要适配真实驱动

### 软件限制

1. **数学库**: 使用简化的数学函数实现（`simple_sin`, `simple_fabs`），精度约 ±0.01
2. **BLE 未实现**: MVP 版本未实现 BLE GATT 服务
3. **OTA 未实现**: 暂不支持固件 OTA 升级

---

## 📈 性能指标

### 技术指标

| 指标 | 目标值 | 当前状态 |
|------|--------|---------|
| 触摸触发成功率 | >98% | ⏳ 待测试 |
| RMS 共振延迟 | <100ms | ✅ 已实现 |
| 续航时间 | 7-10天 | ⏳ 待测试 |
| 防护等级 | IPX4 | ✅ 硬件支持 |
| 充电时间 | ≤1.5小时 | ⏳ 待测试 |

### 商业指标

| 指标 | 目标值 |
|------|--------|
| 硬件定价 | $129 |
| 订阅定价 | $4.99/月 |
| LTV | $142-$183 |
| CAC | $25-$35 |
| LTV/CAC | 4.3-7.3 |

---

## 📞 联系方式

**项目官网**: archbead.com  
**技术支持**: tech@archbead.com  
**商务合作**: business@archbead.com  
**文档反馈**: docs@archbead.com  

**项目地址**: 天津市津南区

---

## 📝 版本历史

- **V2.0** (2026-05-03): nRF54L15 平台移植完成，固件编译成功
- **V1.0** (2026-03-14): nRF52840 原型验证，技术文档体系建立

---

## 📄 许可证

本项目为 ARCH BEAD 内部资料，仅供授权人员查阅。

**版权所有 © 2026 ARCH BEAD**

---

**最后更新**: 2026-05-03  
**维护者**: ARCH BEAD 技术团队  
**文档版本**: V2.0
