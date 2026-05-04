# ARCH BEAD 学习指南

**目标受众**: 新加入项目的开发者  
**预计学习时间**: 2-3 天  
**最后更新**: 2026-05-03

---

## 📚 学习路径

### 第一天: 项目概览与文档阅读

#### 上午 (2-3 小时)

**目标**: 理解项目背景和产品定义

1. **阅读项目总览** (30 分钟)
   - [README.md](./README.md) - 项目简介
   - [PROJECT_INDEX.md](./PROJECT_INDEX.md) - 项目索引

2. **阅读产品文档** (1 小时)
   - [02_产品白皮书](./docs/reference/02_产品白皮书.md) - 商业模式和市场定位
   - [05_详细技术文档](./docs/reference/05_详细技术文档.md) - 产品定义章节

3. **理解核心概念** (30 分钟)
   - 双因子意图判定 (触摸 + 旋转45°)
   - 五行光语系统
   - RMS 实时共振算法
   - 时间型账户模型

**检查点**: 能够用自己的话解释产品的核心价值和技术亮点

#### 下午 (2-3 小时)

**目标**: 理解技术架构

1. **阅读架构文档** (1.5 小时)
   - [01_开发者技术文档](./docs/reference/01_开发者技术文档.md) - 系统架构章节
   - [FIRMWARE_ARCHITECTURE.md](./FIRMWARE_ARCHITECTURE.md) - 固件架构

2. **理解三层架构** (1 小时)
   - 云端层: Whisper + RAG + GPT-4o
   - 应用层: 数字孪生渲染 + BLE 管理
   - 端侧层: 信号处理 + 光效引擎

**检查点**: 能够画出系统架构图，说明数据流向

---

### 第二天: 固件代码学习

#### 上午 (3-4 小时)

**目标**: 理解固件结构和状态机

1. **搭建开发环境** (1 小时)
   - 阅读 [03_固件开发工具使用指南](./docs/reference/03_固件开发工具使用指南.md)
   - 安装 nRF Connect SDK
   - 配置 VS Code 或 Segger Embedded Studio

2. **阅读核心代码** (2 小时)
   - `firmware/src/main.c` - 程序入口
   - `firmware/src/app/app_state_machine.c` - 状态机实现
   - 理解五个状态的转换逻辑

**检查点**: 能够编译固件，理解状态机的工作流程

#### 下午 (3-4 小时)

**目标**: 理解服务层和驱动层

1. **阅读服务层代码** (1.5 小时)
   - `firmware/src/services/light_service.c` - 光效控制
   - `firmware/src/services/audio_service.c` - 音频录制
   - `firmware/src/services/rms_service.c` - RMS 计算
   - `firmware/src/services/motion_service.c` - 运动检测

2. **阅读驱动层代码** (1.5 小时)
   - `firmware/src/drivers/drv_bmi1720.c` - IMU 驱动
   - `firmware/src/drivers/drv_pdm_mic.c` - 麦克风驱动
   - `firmware/src/drivers/drv_fuel_gauge.c` - 电量计驱动

**检查点**: 能够追踪一次完整的录音流程，从触发到数据导出

---

### 第三天: 实践与测试

#### 上午 (2-3 小时)

**目标**: 运行测试和修改代码

1. **运行单元测试** (1 小时)
   ```bash
   west build -b native_sim firmware/tests/unit/rms_service -t run
   west build -b native_sim firmware/tests/unit/motion_service -t run
   west build -b native_sim firmware/tests/unit/app_state_machine -t run
   ```

2. **修改代码并测试** (1-2 小时)
   - 修改 RMS 计算参数
   - 修改光效动画速度
   - 修改状态超时时间
   - 重新编译并运行测试

**检查点**: 能够独立修改代码并验证功能

#### 下午 (2-3 小时)

**目标**: 阅读最新开发文档

1. **阅读迁移文档** (1 小时)
   - [nrf54l15-migration-status](./docs/nrf54l15-migration-status.md)
   - [nrf54l15-build-success-report](./docs/nrf54l15-build-success-report.md)
   - [code-review-fa28322](./docs/code-review-fa28322.md)

2. **理解已知问题** (1 小时)
   - LED Strip 硬件冲突
   - DMIC 驱动适配
   - 数学函数精度

3. **规划下一步工作** (30 分钟)
   - 选择一个待解决的问题
   - 制定解决方案
   - 与团队讨论

**检查点**: 能够独立分析问题并提出解决方案

---

## 🎯 按角色的学习重点

### 固件工程师

**核心技能**:
- Zephyr RTOS 开发
- nRF SDK 使用
- 嵌入式 C 编程
- 硬件驱动开发

**重点文档**:
1. [03_固件开发工具使用指南](./docs/reference/03_固件开发工具使用指南.md)
2. [FIRMWARE_ARCHITECTURE.md](./FIRMWARE_ARCHITECTURE.md)
3. [01_开发者技术文档](./docs/reference/01_开发者技术文档.md) - 固件开发章节

**实践任务**:
- [ ] 编译并烧录固件
- [ ] 修改光效参数
- [ ] 添加新的光效模式
- [ ] 优化 RMS 计算性能

### 应用开发工程师

**核心技能**:
- BLE 通信协议
- 移动应用开发
- 云端 API 集成
- 数字孪生渲染

**重点文档**:
1. [01_开发者技术文档](./docs/reference/01_开发者技术文档.md) - BLE 协议章节
2. [05_详细技术文档](./docs/reference/05_详细技术文档.md)
3. [PROJECT_INDEX.md](./PROJECT_INDEX.md)

**实践任务**:
- [ ] 理解 BLE GATT 服务定义
- [ ] 设计移动应用架构
- [ ] 实现数字孪生渲染
- [ ] 集成云端 API

### 硬件工程师

**核心技能**:
- 电路设计
- PCB 布局
- 硬件调试
- 功耗优化

**重点文档**:
1. [01_开发者技术文档](./docs/reference/01_开发者技术文档.md) - 硬件规格章节
2. [05_详细技术文档](./docs/reference/05_详细技术文档.md) - Donut-Core 架构
3. [nrf54l15-flash-readiness-check](./docs/nrf54l15-flash-readiness-check.md)

**实践任务**:
- [ ] 验证硬件连接
- [ ] 测试 I2C 总线
- [ ] 优化功耗
- [ ] 解决 LED Strip 冲突

---

## 🔑 关键概念速查

### 1. 双因子意图判定

**触发条件**: 触摸 + 旋转45°

**实现位置**: `firmware/src/app/app_state_machine.c`

**关键代码**:
```c
// 检测双击
if (motion_get_double_tap()) {
    state_transition(APP_CONFIRM_WINDOW);
}

// 检测旋转45°
if (g_app_ctx.integrated_angle_deg >= CONFIRM_ROTATION_THRESHOLD_DEG) {
    state_transition(APP_RECORDING);
}
```

### 2. RMS 实时共振

**功能**: 音频能量 → LED 亮度

**实现位置**: `firmware/src/services/rms_service.c`

**关键代码**:
```c
float rms = rms_compute(pcm, samples);      // 计算 RMS
float filtered = rms_lowpass(rms);          // 低通滤波
uint8_t brightness = rms_to_brightness(filtered);  // 映射亮度
light_update_resonance(brightness);         // 更新 LED
```

### 3. 五行光语

**光效模式**:
- `LIGHT_OFF`: 关闭
- `LIGHT_BREATH`: 呼吸 (正弦波)
- `LIGHT_FLASH_WHITE`: 白色闪烁
- `LIGHT_RMS_RESONANCE`: RMS 驱动
- `LIGHT_FINISH_FADE`: 淡出

**实现位置**: `firmware/src/services/light_service.c`

### 4. 状态机

**五个状态**:
1. `APP_IDLE` - 等待双击
2. `APP_CONFIRM_WINDOW` - 等待旋转45°
3. `APP_RECORDING` - 录音 + RMS 反馈
4. `APP_FINISHING` - 淡出效果
5. `APP_EXPORT` - 导出数据

**实现位置**: `firmware/src/app/app_state_machine.c`

---

## 📝 常见问题

### Q1: 如何编译固件？

```bash
cd firmware/
west build -b cb23_nrf54l15_nrf54l15_cpuapp
```

### Q2: 如何运行单元测试？

```bash
west build -b native_sim firmware/tests/unit/rms_service -t run
```

### Q3: 如何查看日志？

```bash
# 使用 J-Link RTT
JLinkRTTClient

# 或使用串口
screen /dev/tty.usbserial-* 115200
```

### Q4: LED Strip 为什么不工作？

nRF54L15 的 UART00/SPI00/TWI00 共享硬件实例，当前使用 UART 调试，所以 SPI 驱动的 LED Strip 被禁用。

### Q5: DMIC 为什么使用 FAKE 模式？

nRF54L15 的 DMIC API 与 nRF52840 不同，需要适配。当前使用 FAKE 模式生成测试数据。

### Q6: 如何添加新的光效模式？

1. 在 `light_service.h` 中添加新的 `light_mode_t` 枚举值
2. 在 `light_service.c` 中实现光效逻辑
3. 在状态机中调用 `light_set_mode()`

---

## 🛠️ 开发工具

### 必备工具

- **nRF Connect SDK**: v2.8.0+
- **ARM GCC**: 15.2.0+
- **CMake**: 3.20+
- **Python**: 3.8+
- **West**: nRF SDK 构建工具

### 推荐工具

- **VS Code**: 代码编辑器
- **Segger Embedded Studio**: 嵌入式 IDE
- **J-Link**: 调试器
- **nRF Connect for Desktop**: 烧录工具

### 调试工具

- **RTT Viewer**: 实时日志查看
- **Logic Analyzer**: 信号分析
- **Oscilloscope**: 波形分析

---

## 📚 参考资料

### 官方文档

- [nRF Connect SDK 文档](https://developer.nordicsemi.com/nRF_Connect_SDK/doc/latest/nrf/index.html)
- [Zephyr RTOS 文档](https://docs.zephyrproject.org/)
- [nRF54L15 产品规格](https://www.nordicsemi.com/Products/nRF54L15)

### 项目文档

- [PROJECT_INDEX.md](./PROJECT_INDEX.md) - 项目索引
- [FIRMWARE_ARCHITECTURE.md](./FIRMWARE_ARCHITECTURE.md) - 固件架构
- [docs/reference/](./docs/reference/) - 技术文档库

---

## ✅ 学习检查清单

### 基础知识

- [ ] 理解产品定义和核心价值
- [ ] 理解三层架构 (云端/应用/端侧)
- [ ] 理解双因子意图判定
- [ ] 理解五行光语系统
- [ ] 理解 RMS 实时共振算法

### 固件开发

- [ ] 能够编译固件
- [ ] 理解状态机工作流程
- [ ] 理解服务层模块职责
- [ ] 理解驱动层接口
- [ ] 能够运行单元测试

### 实践能力

- [ ] 能够修改代码并测试
- [ ] 能够追踪代码执行流程
- [ ] 能够分析日志输出
- [ ] 能够定位和修复 bug
- [ ] 能够添加新功能

### 团队协作

- [ ] 理解 Git 工作流程
- [ ] 理解代码审查流程
- [ ] 能够编写技术文档
- [ ] 能够与团队沟通

---

**文档版本**: V2.0  
**最后更新**: 2026-05-03  
**维护者**: ARCH BEAD 技术团队
