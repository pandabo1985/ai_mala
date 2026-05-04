# ARCH BEAD 固件架构文档

**版本**: V2.0  
**平台**: nRF54L15 (ARM Cortex-M33)  
**RTOS**: Zephyr v3.7.99  
**最后更新**: 2026-05-03

---

## 📋 概览

### 固件统计

- **代码行数**: ~2,559 行
- **源文件**: 29 个 (.c + .h)
- **编译大小**: 34 KB (Flash), 12 KB (RAM)
- **内存使用率**: Flash 2.35%, RAM 6.24%

### 设计原则

1. **分层架构**: 驱动层 → 服务层 → 应用层
2. **状态驱动**: 基于状态机的应用逻辑
3. **事件驱动**: 10ms 定时器驱动的主循环
4. **模块化**: 高内聚低耦合的模块设计
5. **可测试性**: 支持单元测试和硬件自检

---

## 🏗️ 架构分层

```
┌─────────────────────────────────────────────────────────┐
│                    应用层 (App Layer)                    │
│  ┌──────────────────────────────────────────────────┐   │
│  │  main.c - 程序入口                               │   │
│  │  • board_init() → drv_log_init()                 │   │
│  │  • board_self_test_run()                         │   │
│  │  • app_init()                                    │   │
│  │  • while(1) { app_tick_10ms(); k_msleep(10); }  │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  app_state_machine.c - 五状态状态机              │   │
│  │  • APP_IDLE                                      │   │
│  │  • APP_CONFIRM_WINDOW                            │   │
│  │  • APP_RECORDING                                 │   │
│  │  • APP_FINISHING                                 │   │
│  │  • APP_EXPORT                                    │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  board_self_test.c - 硬件自检                    │   │
│  │  • test_mic() - 麦克风测试                       │   │
│  │  • test_fuel_gauge() - 电量计测试                │   │
│  └──────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────┘
                          ↓ 调用
┌─────────────────────────────────────────────────────────┐
│                    服务层 (Service Layer)                │
│  ┌──────────────────────────────────────────────────┐   │
│  │  light_service.c - 光效控制服务                  │   │
│  │  • LIGHT_OFF - LED 关闭                          │   │
│  │  • LIGHT_BREATH - 呼吸效果 (正弦波)              │   │
│  │  • LIGHT_FLASH_WHITE - 白色闪烁                  │   │
│  │  • LIGHT_RMS_RESONANCE - RMS 驱动亮度            │   │
│  │  • LIGHT_FINISH_FADE - 淡出效果                  │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  audio_service.c - 音频录制服务                  │   │
│  │  • 8 kHz, 16-bit mono PCM                        │   │
│  │  • 400 samples/frame (50ms)                      │   │
│  │  • 最大 10 秒 (200 帧)                           │   │
│  │  • 双缓冲机制                                    │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  rms_service.c - RMS 能量计算服务                │   │
│  │  • rms_compute() - 计算 RMS 值                   │   │
│  │  • rms_lowpass() - 低通滤波                      │   │
│  │  • rms_to_brightness() - 映射到亮度              │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  motion_service.c - 运动检测服务                 │   │
│  │  • motion_get_delta_angle_deg() - 角度积分       │   │
│  │  • motion_has_reverse_rotation() - 反向检测      │   │
│  │  • motion_get_double_tap() - 双击检测            │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  export_service.c - 数据导出服务                 │   │
│  │  • 导出录音数据和元数据                          │   │
│  └──────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────┘
                          ↓ 调用
┌─────────────────────────────────────────────────────────┐
│                    驱动层 (Driver Layer)                 │
│  ┌──────────────────────────────────────────────────┐   │
│  │  drv_led_strip.c - WS2812 LED 驱动               │   │
│  │  • 单总线 RGB LED 控制                           │   │
│  │  • 状态: ❌ 禁用 (硬件冲突)                      │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  drv_bmi1720.c - IMU 传感器驱动                  │   │
│  │  • I2C 接口                                      │   │
│  │  • 6 轴加速度计 + 陀螺仪                         │   │
│  │  • 状态: ✅ 就绪                                 │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  drv_pdm_mic.c - PDM 麦克风驱动                  │   │
│  │  • PDM 接口                                      │   │
│  │  • 8 kHz, 16-bit mono                            │   │
│  │  • 状态: ⚠️ FAKE 模式                            │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  drv_fuel_gauge.c - 电量计驱动                   │   │
│  │  • I2C 接口                                      │   │
│  │  • LP6248 芯片                                   │   │
│  │  • 状态: ✅ 就绪                                 │   │
│  └──────────────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────────────┐   │
│  │  drv_log.c - 日志驱动                            │   │
│  │  • 串口日志输出                                  │   │
│  │  • 状态: ✅ 就绪                                 │   │
│  └──────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────┘
                          ↓ 调用
┌─────────────────────────────────────────────────────────┐
│                 Zephyr RTOS + nRF SDK                    │
│  I2C, SPI, PWM, PDM, BLE, GPIO, Timer, Power Management │
└─────────────────────────────────────────────────────────┘

---

## 🔄 状态机详解

### 状态定义

```c
typedef enum {
    APP_IDLE,              // 空闲状态，等待双击触摸
    APP_CONFIRM_WINDOW,    // 确认窗口，等待旋转45°
    APP_RECORDING,         // 录音中，RMS 反馈
    APP_FINISHING,         // 录音结束，淡出效果
    APP_EXPORT,            // 导出数据
} app_state_t;
```

### 状态转换图

```
                    ┌──────────┐
                    │   IDLE   │ 
                    │ 等待双击  │
                    └─────┬────┘
                          │ motion_get_double_tap() == true
                          ↓
                 ┌────────────────┐
                 │ CONFIRM_WINDOW │
                 │ 等待旋转45°    │
                 │ 超时: 3秒      │
                 └────┬───────┬───┘
                      │       │ timeout || reverse_rotation
                      │       └─────────┐
                      │ angle >= 45°    │
                      ↓                 ↓
                 ┌──────────┐      ┌──────────┐
                 │RECORDING │      │   IDLE   │
                 │录音+RMS  │      └──────────┘
                 │超时:10秒 │
                 └─────┬────┘
                       │ timeout || manual_stop
                       ↓
                 ┌──────────┐
                 │FINISHING │
                 │ 淡出效果  │
                 └─────┬────┘
                       │ fade_complete
                       ↓
                 ┌──────────┐
                 │  EXPORT  │
                 │ 导出数据  │
                 └─────┬────┘
                       │ export_complete
                       ↓
                 ┌──────────┐
                 │   IDLE   │
                 └──────────┘
```

### 状态处理函数

| 状态 | 处理函数 | 主要逻辑 |
|------|---------|---------|
| IDLE | `handle_idle_state()` | 检测双击 → 转到 CONFIRM_WINDOW |
| CONFIRM_WINDOW | `handle_confirm_window_state()` | 检测旋转45° 或超时 |
| RECORDING | `handle_recording_state()` | 录音 + RMS计算 + LED反馈 |
| FINISHING | `handle_finishing_state()` | LED淡出效果 |
| EXPORT | `handle_export_state()` | 导出录音数据 |

---

## 📦 模块详解

### 1. 应用层模块

#### main.c - 程序入口

**职责**: 系统初始化和主循环

**关键函数**:
```c
int main(void) {
    board_init();              // 板级初始化
    drv_log_init();            // 日志初始化
    board_self_test_run();     // 硬件自检
    app_init();                // 应用初始化
    
    while (1) {
        app_tick_10ms();       // 状态机 tick
        light_service_tick();  // 光效 tick
        k_msleep(10);          // 10ms 延迟
    }
}
```

**文件位置**: `firmware/src/main.c`


#### app_state_machine.c - 状态机

**职责**: 管理应用状态转换和业务逻辑

**关键数据结构**:
```c
typedef struct {
    app_state_t state;              // 当前状态
    uint32_t state_enter_tick;      // 进入状态的时间戳
    float integrated_angle_deg;     // 积分角度
    uint32_t tick_counter;          // 全局 tick 计数器
} app_ctx_t;
```

**关键常量**:
- `CONFIRM_WINDOW_TIMEOUT_TICKS`: 300 (3秒)
- `RECORDING_TIMEOUT_TICKS`: 1000 (10秒)
- `CONFIRM_ROTATION_THRESHOLD_DEG`: 45.0°

**文件位置**: `firmware/src/app/app_state_machine.c`

### 2. 服务层模块

#### light_service.c - 光效控制

**职责**: 管理 LED 光效模式和动画

**光效模式**:
```c
typedef enum {
    LIGHT_OFF,              // LED 关闭
    LIGHT_BREATH,           // 呼吸效果 (正弦波)
    LIGHT_FLASH_WHITE,      // 白色闪烁
    LIGHT_RMS_RESONANCE,    // RMS 驱动亮度
    LIGHT_FINISH_FADE,      // 淡出效果
} light_mode_t;
```

**关键函数**:
- `light_service_init()` - 初始化光效服务
- `light_service_tick()` - 10ms tick 更新光效
- `light_set_mode()` - 设置光效模式
- `light_update_resonance()` - 更新共振亮度
- `light_flash_white()` - 触发白色闪烁
- `light_finish_and_fadeout()` - 触发淡出

**文件位置**: `firmware/src/services/light_service.c`

#### audio_service.c - 音频录制

**职责**: 管理音频录制和缓冲

**规格**:
- 采样率: 8 kHz
- 格式: 16-bit mono PCM
- 帧大小: 400 samples (50ms)
- 最大时长: 10 秒 (200 帧)
- 缓冲: 双缓冲机制

**关键函数**:
- `audio_service_init()` - 初始化音频服务
- `audio_start_recording()` - 开始录音
- `audio_stop_recording()` - 停止录音
- `audio_has_new_frame()` - 检查是否有新帧
- `audio_get_frame()` - 获取音频帧数据
- `audio_is_recording()` - 检查录音状态
- `audio_get_duration_ms()` - 获取录音时长

**文件位置**: `firmware/src/services/audio_service.c`

#### rms_service.c - RMS 能量计算

**职责**: 计算音频 RMS 值并映射到 LED 亮度

**关键函数**:
- `rms_compute()` - 计算 RMS 值
  ```c
  float rms_compute(int16_t *pcm, uint16_t samples)
  ```
- `rms_lowpass()` - 低通滤波平滑
  ```c
  float rms_lowpass(float rms)
  ```
- `rms_to_brightness()` - 映射到亮度 (0-255)
  ```c
  uint8_t rms_to_brightness(float rms)
  ```
- `rms_service_reset()` - 重置滤波器状态

**文件位置**: `firmware/src/services/rms_service.c`

#### motion_service.c - 运动检测

**职责**: 检测双击、旋转角度和反向旋转

**关键函数**:
- `motion_service_init()` - 初始化 IMU
- `motion_service_update()` - 更新运动状态
- `motion_get_delta_angle_deg()` - 获取积分角度
- `motion_has_reverse_rotation()` - 检测反向旋转
- `motion_get_double_tap()` - 检测双击
- `motion_reset_angle()` - 重置角度积分

**文件位置**: `firmware/src/services/motion_service.c`

### 3. 驱动层模块

#### drv_bmi1720.c - IMU 驱动

**职责**: BMI1720 6轴 IMU 传感器驱动

**接口**: I2C

**功能**:
- 加速度计数据读取
- 陀螺仪数据读取
- 双击检测
- 中断配置

**文件位置**: `firmware/src/drivers/drv_bmi1720.c`

#### drv_pdm_mic.c - 麦克风驱动

**职责**: PDM 麦克风音频采集

**接口**: PDM (Pulse Density Modulation)

**规格**:
- 采样率: 8 kHz
- 格式: 16-bit mono
- 缓冲: 双缓冲 (2 x 400 samples)

**模式**:
- 真实模式: 使用 Zephyr PDM API
- FAKE 模式: 生成测试数据 (当前使用)

**文件位置**: `firmware/src/drivers/drv_pdm_mic.c`

#### drv_fuel_gauge.c - 电量计驱动

**职责**: LP6248 电量计芯片驱动

**接口**: I2C

**功能**:
- 电池电压读取
- 剩余电量百分比
- 充电状态检测

**文件位置**: `firmware/src/drivers/drv_fuel_gauge.c`

#### drv_led_strip.c - LED 驱动

**职责**: WS2812 RGB LED 驱动

**接口**: 单总线 (SPI 模拟)

**状态**: ❌ 禁用 (nRF54L15 硬件冲突)

**原因**: SPI00 与 UART00 共享硬件实例

**文件位置**: `firmware/src/drivers/drv_led_strip.c`

---

## 🔧 编译配置

### Kconfig 配置 (prj.conf)

```ini
# 日志配置
CONFIG_LOG=y
CONFIG_LOG_DEFAULT_LEVEL=3

# 串口配置
CONFIG_SERIAL=y
CONFIG_UART_CONSOLE=y

# I2C 配置
CONFIG_I2C=y

# PWM 配置
CONFIG_PWM=y

# PDM 麦克风 (FAKE 模式)
CONFIG_PDM_MIC_FAKE_MODE=y

# 禁用配置
# CONFIG_LED_STRIP=n  # 硬件冲突
# CONFIG_ZTEST=n      # 与 main() 冲突
```

### CMake 配置 (CMakeLists.txt)

```cmake
cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(23ab_firmware)

target_sources(app PRIVATE
    src/main.c
    src/board/board_config.c
    src/drivers/drv_log.c
    src/drivers/drv_led_strip.c
    src/drivers/drv_bmi1720.c
    src/drivers/drv_pdm_mic.c
    src/drivers/drv_fuel_gauge.c
    src/services/light_service.c
    src/services/rms_service.c
    src/services/motion_service.c
    src/services/audio_service.c
    src/services/export_service.c
    src/app/app_state_machine.c
    src/app/board_self_test.c
)

target_include_directories(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
```

---

## 📊 内存布局

### Flash 分区

```
0x00000 - 0x10000: MCUboot (64 KB)
0x10000 - 0x50000: Image-0 (256 KB)  ← 当前固件
0x50000 - 0x90000: Image-1 (256 KB)  ← OTA 备份
0x90000 - 0x98000: Storage (32 KB)   ← 配置存储
```

### 内存使用

| 区域 | 已使用 | 总大小 | 使用率 |
|------|--------|--------|--------|
| Flash | 34 KB | 1428 KB | 2.35% |
| RAM | 12 KB | 188 KB | 6.24% |

**分析**:
- ✅ Flash 使用率极低，有充足空间用于功能扩展
- ✅ RAM 使用率合理，内存充足
- ✅ 固件大小适合 OTA 更新

---

## 🧪 测试框架

### 单元测试

**测试套件**:
1. `tests/unit/rms_service/` - RMS 计算测试
2. `tests/unit/motion_service/` - 运动检测测试
3. `tests/unit/app_state_machine/` - 状态机测试

**运行方式**:
```bash
# 在 native_sim 平台运行
west build -b native_sim firmware/tests/unit/rms_service -t run
```

### 硬件自检

**自检项**:
- ✅ 麦克风初始化
- ✅ 电量计 I2C 通信
- ❌ LED 测试 (已移除)
- ❌ IMU 测试 (已移除)

**日志输出**:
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

## ⚠️ 已知问题

### 1. LED Strip 硬件冲突

**问题**: nRF54L15 的 UART00/SPI00/TWI00 共享同一个硬件实例

**影响**: 无法同时使用串口调试和 LED Strip

**解决方案**:
- 方案 1: 使用其他 SPI 实例 (需要硬件支持)
- 方案 2: 使用 GPIO 位操作驱动 WS2812 (性能较低)
- 方案 3: 禁用串口调试 (不推荐)

### 2. DMIC 驱动适配

**问题**: nRF54L15 的 DMIC API 与 nRF52840 不同

**当前状态**: 使用 FAKE 模式生成测试数据

**待完成**: 适配真实 DMIC 驱动

### 3. 数学函数精度

**问题**: 使用简化的 `simple_sin()` 和 `simple_fabs()`

**精度**: 约 ±0.01

**影响**: 呼吸灯效果可能不够平滑

**建议**: 添加单元测试验证精度，或使用查找表

---

## 🚀 下一步计划

### 短期 (1-2 周)

- [ ] 硬件烧录测试
- [ ] 真实 DMIC 驱动适配
- [ ] LED Strip 硬件冲突解决
- [ ] 数学函数精度测试

### 中期 (1-2 月)

- [ ] BLE GATT 服务实现
- [ ] 云端 API 集成
- [ ] OTA 固件升级
- [ ] 功耗优化

### 长期 (3-6 月)

- [ ] 移动应用开发
- [ ] 生产测试工具
- [ ] 批量生产准备

---

**文档版本**: V2.0  
**最后更新**: 2026-05-03  
**维护者**: ARCH BEAD 固件团队
