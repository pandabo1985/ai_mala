# 23AB 智能单珠端侧功能清单 — 固件系统 MVP 设计

## 1. 文档目标

本文档面向“新手单人负责固件系统、硬件由同事提供板子”的执行场景，基于 `方案 - 23AB智能单珠端侧功能清单.pdf` 对端侧需求进行裁剪、重组和落地化设计，输出一份可执行的设备侧 MVP 方案。

本文档解决的问题：

- 明确哪些需求进入当前 MVP，哪些暂缓
- 给出适合新手的固件分层与模块边界
- 定义核心交互流程和代码逻辑
- 提供一周硬件适配计划
- 提供 6~8 周的完整固件系统推进排期

## 2. 当前结论

### 2.1 项目边界

- 目标形态：`MVP`
- 执行人力：`新手单人`
- 协作方式：`可咨询 AI 和专家`
- 硬件条件：`板子由硬件同学负责`，可提供完整 `原理图 + pinmap`
- 当前任务：`做板子的系统/固件`，不是画板

### 2.2 本期 MVP 范围

本期只做设备侧最小可验证闭环：

- 双击唤醒
- 2 秒确认窗口
- 单向旋转 ≥ 45° 判定成功
- 10 秒录音
- 每 50ms 计算 RMS
- 根据 RMS 做实时灯光亮度联动
- 结束后做收束灯效
- 通过 RTT/UART 输出日志、RMS 序列和录音摘要

### 2.3 本期不做

以下内容不纳入当前 MVP：

- BLE / GATT / 音频传输
- ADPCM 压缩
- App 联动
- 日切主题色完整逻辑
- 成熟 Flag
- OTA / DFU
- 无线充电联动
- 工厂模式
- 产品级低功耗极限优化

## 3. 需求重组

原始 PDF 需求中，当前 MVP 保留如下核心链路：

1. 双击触发唤醒
2. 2 秒内旋转确认
3. 成功后短闪反馈
4. 开始 10 秒录音
5. 录音期间每 50ms 提取一次 RMS
6. 灯光随 RMS 做共振变化
7. 录音结束，执行收束灯效
8. 输出调试数据，返回待机

这条链路是当前版本最小但完整的“设备侧价值闭环”。

## 4. 推荐方案

### 4.1 方案选择

本项目采用：`固件系统先解耦，硬件适配后替换真实驱动`。

这是最适合新手的实现路径，原因如下：

- 板级变化主要集中在引脚、总线、初始化和驱动细节
- 如果上层业务和底层驱动提前分离，换板或调板成本最低
- 可以先用假实现把状态机和服务层跑通，再逐步替换成真实外设
- 符合“一周硬件适配”的节奏

### 4.2 核心原则

- 先通链路，再抠精度
- 先做模块边界，再写具体驱动
- 先保证可观测性，再做优化
- 先做设备侧闭环，再考虑 BLE / App 扩展

## 5. 系统架构

采用四层结构：

- `board`：板级配置
- `drivers`：外设驱动
- `services`：设备能力封装
- `app`：业务状态机

依赖关系固定为：

`app -> services -> drivers -> board`

禁止反向依赖。

### 5.1 board 层

职责：

- 管理 pinmap
- 管理外设实例选择
- 管理板卡版本差异
- 管理基础初始化顺序

### 5.2 drivers 层

职责：

- 对接真实硬件
- 隐藏 GPIO / PWM / I2C / SPI / PDM 细节
- 提供稳定的最小设备能力

包含：

- `drv_log`
- `drv_led_pwm`
- `drv_bmi270`
- `drv_pdm_mic`

### 5.3 services 层

职责：

- 将原始驱动能力转成业务可用能力
- 做缓冲、状态管理、算法处理和统一控制

包含：

- `motion_service`
- `audio_service`
- `rms_service`
- `light_service`
- `export_service`

### 5.4 app 层

职责：

- 管理主状态机
- 串联交互流程
- 负责超时、失败和回退路径

## 6. 核心流程设计

### 6.1 状态定义

建议状态如下：

- `APP_IDLE`
- `APP_CONFIRM_WINDOW`
- `APP_RECORDING`
- `APP_FINISHING`
- `APP_EXPORT`

### 6.2 流程说明

#### APP_IDLE

- 等待双击唤醒
- 默认灯效可为呼吸或常灭

#### APP_CONFIRM_WINDOW

- 进入时闪 50ms 白光
- 开启 2 秒确认窗口
- 周期读取 Z 轴角速度并积分
- 若累计角度 ≥ 45° 且方向一致，进入录音
- 若超时或反向回转，返回待机

#### APP_RECORDING

- 开始 10 秒录音
- 每 50ms 取一帧 PCM
- 计算 RMS 并做一阶平滑
- 将平滑后结果映射到灯光亮度
- 保存调试信息和 RMS 序列

#### APP_FINISHING

- 停止麦克风
- 亮灯约 80ms
- 2 秒渐暗到黑

#### APP_EXPORT

- 输出录音总时长、字节数、RMS 序列和关键事件
- 返回待机

## 7. 模块设计

### 7.1 board_config

建议数据结构：

```c
typedef struct {
    uint32_t led_r_pin;
    uint32_t led_g_pin;
    uint32_t led_b_pin;
    uint32_t imu_scl_pin;
    uint32_t imu_sda_pin;
    uint32_t imu_int_pin;
    uint32_t mic_clk_pin;
    uint32_t mic_data_pin;
    bool use_rtt_log;
} board_config_t;
```

建议接口：

```c
void board_init(void);
const board_config_t* board_get_config(void);
```

### 7.2 drv_log

```c
void log_init(void);
void log_info(const char *fmt, ...);
void log_warn(const char *fmt, ...);
void log_error(const char *fmt, ...);
```

### 7.3 drv_led_pwm

```c
void led_init(void);
void led_set_rgb(uint8_t r, uint8_t g, uint8_t b);
void led_set_brightness(uint8_t brightness);
void led_off(void);
```

### 7.4 drv_bmi270

```c
bool imu_init(void);
bool imu_read_accel(float *ax, float *ay, float *az);
bool imu_read_gyro(float *gx, float *gy, float *gz);
bool imu_read_chip_id(uint8_t *chip_id);
bool imu_is_double_tap(void);
```

说明：`imu_is_double_tap()` 建议保留“真实 IMU 检测版”和“按键模拟版”两种实现，方便系统先跑通。

### 7.5 drv_pdm_mic

```c
bool mic_init(void);
bool mic_start(void);
void mic_stop(void);
bool mic_has_frame(void);
bool mic_get_frame(int16_t **pcm, uint16_t *samples);
```

建议音频帧规格：

- `8kHz`
- `16-bit`
- `mono`
- `50ms/frame`
- 每帧 `400 samples`

### 7.6 motion_service

```c
void motion_service_init(void);
void motion_service_reset(void);
void motion_service_update(void);

bool motion_double_tap_detected(void);
float motion_get_delta_angle_deg(void);
bool motion_has_reverse_rotation(void);
```

MVP 中只关注两件事：

- 双击事件
- Z 轴角度增量

### 7.7 audio_service

```c
void audio_service_init(void);
bool audio_start_record(uint32_t duration_ms);
void audio_stop_record(void);
bool audio_has_new_frame(void);
bool audio_get_frame(int16_t **pcm, uint16_t *samples);
bool audio_record_timeout(void);
uint32_t audio_get_recorded_bytes(void);
```

### 7.8 rms_service

```c
void rms_service_init(void);
float rms_compute(int16_t *pcm, uint16_t samples);
float rms_lowpass(float current);
uint8_t rms_to_brightness(float rms);
```

RMS 逻辑：

1. 计算每帧均方根
2. 做一阶低通平滑
3. 限幅
4. 映射为 0~255 亮度

### 7.9 light_service

```c
typedef enum {
    LIGHT_OFF,
    LIGHT_BREATH,
    LIGHT_FLASH_WHITE,
    LIGHT_RMS_RESONANCE,
    LIGHT_FINISH_FADE
} light_mode_t;

void light_service_init(void);
void light_set_mode(light_mode_t mode);
void light_set_theme_color(uint8_t r, uint8_t g, uint8_t b);
void light_update_resonance(uint8_t brightness);
void light_flash_white(uint32_t duration_ms);
void light_finish_and_fadeout(void);
bool light_finish_done(void);
void light_service_tick(void);
```

### 7.10 export_service

```c
void export_service_init(void);
void export_push_rms(float rms);
void export_mark_event(const char *event_name);
void export_audio_summary(uint32_t bytes, uint32_t duration_ms);
void export_flush(void);
bool export_done(void);
```

### 7.11 app_state_machine

```c
typedef enum {
    APP_IDLE,
    APP_CONFIRM_WINDOW,
    APP_RECORDING,
    APP_FINISHING,
    APP_EXPORT
} app_state_t;

void app_init(void);
void app_tick_10ms(void);
void app_enter_state(app_state_t next);
app_state_t app_get_state(void);
```

## 8. 代码逻辑建议

### 8.1 应用上下文

```c
typedef struct {
    app_state_t state;
    uint32_t state_enter_ms;
    float integrated_angle_deg;
    bool wake_triggered;
    bool record_done;
} app_ctx_t;
```

### 8.2 关键流程

建议逻辑如下：

1. `APP_IDLE` 中等待双击事件
2. 进入 `APP_CONFIRM_WINDOW` 后清零累计角度
3. 周期读取 `motion_service` 输出的角度增量
4. 成功则进入 `APP_RECORDING`
5. 在录音态每 50ms 处理一帧音频并更新灯光
6. 超时后进入 `APP_FINISHING`
7. 渐暗完成后进入 `APP_EXPORT`
8. 导出结束后回到 `APP_IDLE`

## 9. 新手实施顺序

### 9.1 推荐文件创建顺序

第一批：先写不依赖真实硬件的部分

- `app/app_state_machine.h`
- `app/app_state_machine.c`
- `services/light_service.h`
- `services/light_service.c`
- `services/rms_service.h`
- `services/rms_service.c`
- `services/export_service.h`
- `services/export_service.c`

第二批：板级和基础驱动

- `board/board_config.h`
- `board/board_config.c`
- `drivers/drv_log.h`
- `drivers/drv_log.c`
- `drivers/drv_led_pwm.h`
- `drivers/drv_led_pwm.c`

第三批：动作链路

- `drivers/drv_bmi270.h`
- `drivers/drv_bmi270.c`
- `services/motion_service.h`
- `services/motion_service.c`

第四批：音频链路

- `drivers/drv_pdm_mic.h`
- `drivers/drv_pdm_mic.c`
- `services/audio_service.h`
- `services/audio_service.c`

最后：

- `main.c`

### 9.2 推荐实现顺序

1. 所有 `.h` 先定义接口
2. 所有 `.c` 先写空实现，确保可编译
3. 用假驱动跑通状态机
4. 替换真实 LED
5. 替换真实 BMI270
6. 替换真实 PDM 麦克风
7. 完成整机联调

### 9.3 假实现策略

第一版必须允许：

- 用按键模拟双击
- 用固定增量模拟旋转确认
- 用假音频帧模拟 RMS 变化
- 用定时器模拟录音完成

这样即使硬件某个外设暂时不通，上层系统也能推进。

## 10. 一周硬件适配计划

### Day 1 — 资料整理

- 吃透原理图
- 整理 pinmap
- 确认 IMU、麦克风、LED、日志口、下载口
- 输出自己的简化版引脚表

### Day 2 — 板级 bring-up

- 完成 `board_init`
- 完成 `log_init`
- 完成 LED 点亮
- 输出启动日志

### Day 3 — IMU 探活

- 读取 BMI270 芯片 ID
- 读取基础加速度和角速度数据
- 确认总线工作正常

### Day 4 — 麦克风探活

- 初始化 PDM
- 获取短帧原始数据
- 验证采样链路是否起得来

### Day 5 — 接入状态机

- 用按键或假事件先跑主流程
- 完成 `IDLE -> CONFIRM -> RECORDING -> FINISHING -> EXPORT`

### Day 6 — 接入 RMS 灯效

- 每 50ms 处理一帧数据
- 完成 `RMS -> brightness`
- 跑通共振灯效

### Day 7 — 整体联调

- 串起完整流程
- 输出事件日志和 RMS 序列
- 做 3~5 次重复测试

### 一周验收标准

必须达到：

- 板子可稳定烧录
- 启动日志正常
- LED 可控
- BMI270 可读
- 麦克风可采样
- 主状态机能跑通
- RMS 灯效能明显跟随音量变化

## 11. 完整排期

### 11.1 总体估算

在“硬件同学出板、你负责系统”的前提下：

- 板子已可用：`6~8 周`
- 边等板边开发：`8~10 周`
- 首板存在硬件问题：`10~12 周`

### 11.2 推荐版本

推荐按 `8 周` 做计划：

- `第 1 周`：板级 bring-up 与日志/灯/基础连通
- `第 2 周`：IMU 驱动与旋转确认链路
- `第 3 周`：双击触发与动作调参
- `第 4 周`：麦克风驱动与短时录音
- `第 5 周`：10 秒录音与缓冲管理
- `第 6 周`：RMS 计算与灯效联动
- `第 7 周`：整机主链路联调
- `第 8 周`：参数优化、异常恢复、演示固化

## 12. 风险与缓解

### 12.1 主要风险

- pinmap 错误或信息不全
- BMI270 总线不通
- PDM 时钟与采样配置错误
- 录音缓冲设计不合理
- 上层状态机和底层驱动耦合过紧
- 没有统一日志导致排障困难

### 12.2 缓解手段

- 第一天先输出自己的 pinmap 整理版
- 所有模块先写接口和空实现
- 所有关键状态切换打日志
- 先用假实现打通上层
- 先导出 RMS 和摘要，不一开始追求完整 PCM 外发

## 13. 成功标准

当以下条件全部满足时，可认定本期设备侧 MVP 完成：

- 板子可稳定运行并重复测试
- 双击/模拟双击可以唤醒流程
- 旋转确认逻辑可用
- 能稳定录制 10 秒音频
- 灯光能随声音强弱明显变化
- 结束收束效果正常
- 调试日志和 RMS 序列可导出

## 14. 下一步建议

在本设计确认后，下一步应单独编写实施计划，内容包括：

- 每周任务分解
- 文件级任务清单
- 每天验收标准
- 与硬件联调的依赖关系
- 问题跟踪机制

该实施计划应基于本设计展开，而不是重新定义需求范围。

---

## 附录 A: 实施状态 (2026-03-18)

### 已完成的实施

本设计文档的 MVP 范围已完整实施，包括：

**代码结构** (按设计的四层架构)：
- `board/` - 板级配置和初始化
- `drivers/` - LED PWM、BMI270 IMU、PDM 麦克风、日志驱动
- `services/` - 灯光、RMS、动作、音频、导出服务
- `app/` - 状态机和板级自检

**核心功能**：
- 五状态状态机：IDLE → CONFIRM_WINDOW → RECORDING → FINISHING → EXPORT
- 双击唤醒 (支持真实 IMU 和假实现)
- 2 秒旋转确认窗口 (Z 轴 ≥45°)
- 10 秒音频录制 (8kHz, 16-bit mono, 50ms/frame)
- 实时 RMS 计算和灯光联动
- 收束灯效 (80ms 亮灯 + 2 秒渐暗)
- 调试数据导出 (RMS 序列、音频摘要、事件日志)

**测试覆盖**：
- RMS 服务单元测试 (host-side)
- 动作服务单元测试 (host-side)
- 状态机单元测试 (host-side)
- 板级自检 (on-device)

**假实现支持**：
- `CONFIG_BMI270_FAKE=y` - 使用假 IMU 数据
- `CONFIG_PDM_MIC_FAKE_MODE=y` - 使用假音频数据
- 允许在无硬件情况下验证上层逻辑

**文档**：
- `firmware/README.md` - 构建、烧录、测试说明
- `docs/superpowers/plans/bringup-checklist-23ab.md` - 硬件调试清单
- `docs/superpowers/plans/2026-03-17-23ab-firmware-system-mvp-plan.md` - 实施计划

### 已知限制

**硬件集成**：
- BMI270 驱动使用假实现，需要真实 I2C/SPI 集成
- PDM 麦克风驱动使用假模式，需要真实 PDM 外设集成
- Pinmap 使用占位符，需要根据实际硬件原理图更新

**功能范围** (按设计不包含)：
- BLE/GATT 通信
- ADPCM 压缩
- App 联动
- 日切主题色
- OTA/DFU
- 产品级低功耗优化

**测试**：
- 自检仅验证初始化，不验证完整传感器操作
- 缺少自动化集成测试
- 需要在真实硬件上进行完整验证

### 硬件适配路径

当硬件板可用时，按以下顺序进行适配：

1. **Day 1**：更新 pinmap 和设备树配置
2. **Day 2**：验证 LED PWM 和日志输出
3. **Day 3**：集成真实 BMI270 I2C 驱动
4. **Day 4**：集成真实 PDM 麦克风驱动
5. **Day 5**：接入状态机，跑通主流程
6. **Day 6**：调试 RMS 灯效联动
7. **Day 7**：整机联调和参数优化

详细步骤参见 `docs/superpowers/plans/bringup-checklist-23ab.md`。

### 验收标准

当前 MVP 实施满足以下验收标准：

✅ 代码结构符合四层架构设计
✅ 状态机实现五个核心状态
✅ 支持双击唤醒 (假实现)
✅ 支持旋转确认 (角度积分逻辑)
✅ 10 秒音频录制 (假实现)
✅ RMS 计算和平滑
✅ 灯光模式和共振效果
✅ 收束灯效
✅ 调试数据导出
✅ 单元测试覆盖核心算法
✅ 板级自检框架
✅ 构建系统配置
✅ 文档完整 (README、设计文档、调试清单)

⏳ 待硬件适配：
- 真实 BMI270 I2C 驱动
- 真实 PDM 麦克风驱动
- 实际 pinmap 配置
- 硬件上的端到端验证
