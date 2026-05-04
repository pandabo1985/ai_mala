# Analysis 2: 状态机深度分析

**分析日期**: 2026-05-03  
**分析方法**: 形式化验证状态机的正确性

---

## 🔄 状态机模型

### 状态定义

```c
typedef enum {
    APP_IDLE,              // S0: 空闲状态
    APP_CONFIRM_WINDOW,    // S1: 确认窗口
    APP_RECORDING,         // S2: 录音中
    APP_FINISHING,         // S3: 结束中
    APP_EXPORT,            // S4: 导出中
} app_state_t;
```

### 状态转换图

```
     ┌─────────────────────────────────────┐
     │                                     │
     ↓                                     │
┌─────────┐  double_tap   ┌──────────────┐│
│  IDLE   │──────────────→│CONFIRM_WINDOW││
│   S0    │               │      S1      ││
└─────────┘               └──┬───────┬───┘│
     ↑                       │       │    │
     │                       │timeout│    │
     │                       │reverse│    │
     │                       ↓       │    │
     │                    ┌─────────┐    │
     │                    │  IDLE   │    │
     │                    │   S0    │    │
     │                    └─────────┘    │
     │                       │            │
     │                  angle≥45°        │
     │                       ↓            │
     │                  ┌──────────┐     │
     │                  │RECORDING │     │
     │                  │    S2    │     │
     │                  └────┬─────┘     │
     │                       │            │
     │                  timeout/stop     │
     │                       ↓            │
     │                  ┌──────────┐     │
     │                  │FINISHING │     │
     │                  │    S3    │     │
     │                  └────┬─────┘     │
     │                       │            │
     │                  fade_done        │
     │                       ↓            │
     │                  ┌──────────┐     │
     │                  │  EXPORT  │     │
     │                  │    S4    │     │
     │                  └────┬─────┘     │
     │                       │            │
     │                  export_done      │
     └───────────────────────┘            │
                                          │
     ┌────────────────────────────────────┘
     │ 所有异常情况
     ↓
┌─────────┐
│  IDLE   │
│   S0    │
└─────────┘
```

---

## 🔍 状态不变量分析

### 状态不变量定义

每个状态应该满足的条件：

#### S0: IDLE
```
Invariant_S0:
  - audio_is_recording() == false
  - light_mode == LIGHT_OFF
  - integrated_angle_deg == 0
```

#### S1: CONFIRM_WINDOW
```
Invariant_S1:
  - audio_is_recording() == false
  - light_mode == LIGHT_BREATH
  - 0 <= elapsed_ticks <= CONFIRM_WINDOW_TIMEOUT_TICKS
  - integrated_angle_deg >= 0
```

#### S2: RECORDING
```
Invariant_S2:
  - audio_is_recording() == true
  - light_mode == LIGHT_RMS_RESONANCE
  - 0 <= elapsed_ticks <= RECORDING_TIMEOUT_TICKS
  - audio_duration_ms <= 10000
```

#### S3: FINISHING
```
Invariant_S3:
  - audio_is_recording() == false
  - light_mode == LIGHT_FINISH_FADE
  - fade_complete == false (until done)
```

#### S4: EXPORT
```
Invariant_S4:
  - audio_is_recording() == false
  - export_done() == false (until done)
```

### 不变量违反检测

#### 问题 9: S2状态不变量可能违反 🔴

**位置**: `app_state_machine.c:185-214`

```c
static void handle_recording_state(void)
{
    uint32_t elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;

    /* Process audio frames and update RMS feedback */
    if (audio_has_new_frame()) {
        // ... 处理音频帧
    }

    /* Check for recording timeout */
    if (elapsed_ticks >= RECORDING_TIMEOUT_TICKS) {
        state_transition(APP_FINISHING);
    }
}
```

**问题**: 
- 没有检查 `audio_is_recording()` 是否为 true
- 如果音频服务启动失败，状态机仍然在 RECORDING 状态
- 违反了 Invariant_S2

**验证**:
```c
// 进入 RECORDING 状态
state_transition(APP_RECORDING);
  → audio_start_recording() 返回 false (失败)
  → 但 g_app_ctx.state 已经是 APP_RECORDING
  → audio_is_recording() == false
  → 违反 Invariant_S2
```

**修复**:
```c
static void handle_recording_state(void)
{
    // 验证不变量
    if (!audio_is_recording()) {
        log_error("[APP] Invariant violation: not recording in RECORDING state");
        state_transition(APP_IDLE);
        return;
    }
    
    // ... 正常处理
}
```

---

## 🔀 状态转换完整性分析

### 转换矩阵

| 从\到 | IDLE | CONFIRM | RECORDING | FINISHING | EXPORT |
|-------|------|---------|-----------|-----------|--------|
| **IDLE** | ✅ | ✅ | ❌ | ❌ | ❌ |
| **CONFIRM** | ✅ | ❌ | ✅ | ❌ | ❌ |
| **RECORDING** | ❌ | ❌ | ❌ | ✅ | ❌ |
| **FINISHING** | ❌ | ❌ | ❌ | ❌ | ✅ |
| **EXPORT** | ✅ | ❌ | ❌ | ❌ | ❌ |

✅ = 合法转换  
❌ = 非法转换

### 非法转换检测

#### 问题 10: 缺少非法转换检测 ⚠️

**位置**: `app_state_machine.c:95-144`

```c
static void state_transition(app_state_t new_state)
{
    if (g_app_ctx.state == new_state) {
        return;  // 只检查了自转换
    }
    
    // 没有检查转换是否合法
    g_app_ctx.state = new_state;
}
```

**问题**: 
- 可以从任意状态转换到任意状态
- 没有转换合法性检查
- 可能导致状态机混乱

**建议**:
```c
static bool is_valid_transition(app_state_t from, app_state_t to)
{
    static const bool transition_matrix[5][5] = {
        // IDLE, CONFIRM, RECORDING, FINISHING, EXPORT
        {true,  true,    false,     false,     false},  // from IDLE
        {true,  false,   true,      false,     false},  // from CONFIRM
        {false, false,   false,     true,      false},  // from RECORDING
        {false, false,   false,     false,     true},   // from FINISHING
        {true,  false,   false,     false,     false},  // from EXPORT
    };
    
    return transition_matrix[from][to];
}

static void state_transition(app_state_t new_state)
{
    if (g_app_ctx.state == new_state) {
        return;
    }
    
    if (!is_valid_transition(g_app_ctx.state, new_state)) {
        log_error("[APP] Invalid transition: %d -> %d", 
                  g_app_ctx.state, new_state);
        // 强制回到 IDLE
        new_state = APP_IDLE;
    }
    
    // ... 执行转换
}
```

---

## ⏱️ 超时处理分析

### 超时定义

| 状态 | 超时时间 | 超时动作 |
|------|---------|---------|
| CONFIRM_WINDOW | 3秒 | → IDLE |
| RECORDING | 10秒 | → FINISHING |
| FINISHING | 2秒 | → EXPORT |
| EXPORT | 无限制 | - |

### 超时问题分析

#### 问题 11: EXPORT 状态无超时保护 ⚠️

**位置**: `app_state_machine.c:224-235`

```c
static void handle_export_state(void)
{
    if (!export_done()) {
        export_flush();
    }

    if (export_done()) {
        state_transition(APP_IDLE);
    }
}
```

**问题**:
- 如果 `export_flush()` 卡住，永远不会返回
- 如果 `export_done()` 永远返回 false，死循环
- 没有超时保护

**场景**:
```
T0: 进入 EXPORT 状态
T1: 调用 export_flush()
T2: export_flush() 中的日志输出卡住（串口故障）
T3: 永远不会返回
T4: 状态机卡死在 EXPORT 状态
```

**建议**:
```c
#define EXPORT_TIMEOUT_TICKS (500)  // 5秒

static void handle_export_state(void)
{
    uint32_t elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    
    // 超时保护
    if (elapsed_ticks >= EXPORT_TIMEOUT_TICKS) {
        log_error("[APP] Export timeout, forcing to IDLE");
        state_transition(APP_IDLE);
        return;
    }
    
    if (!export_done()) {
        export_flush();
    }

    if (export_done()) {
        state_transition(APP_IDLE);
    }
}
```

#### 问题 12: FINISHING 状态超时未实现 ⚠️

**位置**: `app_state_machine.c:216-222`

```c
static void handle_finishing_state(void)
{
    if (light_finish_done()) {
        state_transition(APP_EXPORT);
    }
}
```

**问题**:
- 只检查 `light_finish_done()`
- 如果光效服务卡住，永远不会完成
- 没有超时保护

**建议**:
```c
#define FINISHING_TIMEOUT_TICKS (300)  // 3秒（淡出2秒+1秒余量）

static void handle_finishing_state(void)
{
    uint32_t elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    
    // 超时保护
    if (elapsed_ticks >= FINISHING_TIMEOUT_TICKS) {
        log_warn("[APP] Finishing timeout, forcing to EXPORT");
        state_transition(APP_EXPORT);
        return;
    }
    
    if (light_finish_done()) {
        state_transition(APP_EXPORT);
    }
}
```

---

## 🔄 状态恢复分析

### 异常恢复路径

```
任意状态
    ↓ 异常发生
检测异常
    ↓
清理资源
    ↓
强制转换到 IDLE
```

### 异常恢复问题

#### 问题 13: 缺少异常恢复机制 🔴

**位置**: 整个状态机

**问题**:
- 没有异常检测
- 没有资源清理
- 没有强制恢复

**场景**:
```
S2: RECORDING 状态
  → 音频服务崩溃
  → audio_is_recording() 返回 false
  → 但状态机仍在 RECORDING
  → 永远不会超时（因为没有新帧）
  → 状态机卡死
```

**建议**: 添加看门狗和异常恢复

```c
// 在 app_tick_10ms() 中添加
void app_tick_10ms(void)
{
    g_app_ctx.tick_counter++;
    
    // 异常检测
    if (detect_anomaly()) {
        log_error("[APP] Anomaly detected, forcing recovery");
        force_recovery();
        return;
    }
    
    // 正常状态处理
    switch (g_app_ctx.state) {
    // ...
    }
}

static bool detect_anomaly(void)
{
    // 检测状态不变量
    switch (g_app_ctx.state) {
    case APP_RECORDING:
        if (!audio_is_recording()) {
            return true;  // 不变量违反
        }
        break;
    case APP_IDLE:
        if (audio_is_recording()) {
            return true;  // 不变量违反
        }
        break;
    }
    
    // 检查状态停留时间
    uint32_t elapsed = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    if (elapsed > 6000) {  // 60秒
        return true;  // 状态停留过久
    }
    
    return false;
}

static void force_recovery(void)
{
    // 清理资源
    if (audio_is_recording()) {
        audio_stop_recording();
    }
    
    // 重置服务
    rms_service_reset();
    motion_reset_angle();
    
    // 强制回到 IDLE
    g_app_ctx.state = APP_IDLE;
    g_app_ctx.state_enter_tick = g_app_ctx.tick_counter;
    g_app_ctx.integrated_angle_deg = 0.0f;
    
    light_set_mode(LIGHT_OFF);
}
```

---

## 🎯 边界条件分析

### 边界条件测试

#### 测试用例 1: 快速双击

```
场景: 用户在 CONFIRM_WINDOW 期间再次双击
预期: 忽略第二次双击
实际: 未测试
```

**代码检查**:
```c
static void handle_confirm_window_state(void)
{
    // 没有检查双击事件
    // 如果用户再次双击，会被忽略（因为不在 IDLE 状态）
    // 行为正确
}
```

✅ 边界条件处理正确

#### 测试用例 2: 角度恰好45°

```
场景: 旋转角度恰好等于45°
预期: 转换到 RECORDING
实际: 正确
```

**代码检查**:
```c
if (g_app_ctx.integrated_angle_deg >= CONFIRM_ROTATION_THRESHOLD_DEG) {
    state_transition(APP_RECORDING);
}
```

✅ 使用 >= 运算符，边界条件正确

#### 测试用例 3: 超时边界

```
场景: elapsed_ticks 恰好等于超时值
预期: 触发超时
实际: 正确
```

**代码检查**:
```c
if (elapsed_ticks >= CONFIRM_WINDOW_TIMEOUT_TICKS) {
    state_transition(APP_IDLE);
}
```

✅ 使用 >= 运算符，边界条件正确

#### 测试用例 4: 录音时长边界 ⚠️

```
场景: 录音恰好10秒
预期: 停止录音
实际: 可能超过10秒
```

**代码检查**:
```c
// app_state_machine.c
if (elapsed_ticks >= RECORDING_TIMEOUT_TICKS) {  // 1000 ticks = 10秒
    state_transition(APP_FINISHING);
}

// audio_service.c
#define AUDIO_MAX_DURATION_MS 10000
// 但没有在 audio_service 中检查这个限制
```

**问题**: 
- 状态机在10秒时转换状态
- 但 audio_service 可能还在录音
- 没有强制停止

**建议**: 在 state_transition 中强制停止录音

---

## 📊 状态机问题汇总

| 问题 | 严重程度 | 影响 | 位置 |
|------|---------|------|------|
| S2不变量违反 | Critical | 状态不一致 | app_state_machine.c:185 |
| 缺少非法转换检测 | Important | 状态混乱 | app_state_machine.c:95 |
| EXPORT无超时保护 | Important | 状态卡死 | app_state_machine.c:224 |
| FINISHING无超时 | Important | 状态卡死 | app_state_machine.c:216 |
| 缺少异常恢复 | Critical | 系统卡死 | 整个状态机 |
| 录音时长边界 | Minor | 超时不准 | app_state_machine.c:211 |

**新发现问题**: 6个  
**Critical**: 2个  
**Important**: 3个  
**Minor**: 1个

---

## 🎯 修复建议优先级

### P0 - 立即修复
1. **缺少异常恢复** - 可能导致系统卡死
2. **S2不变量违反** - 导致状态不一致

### P1 - 高优先级
3. **EXPORT无超时保护** - 可能卡死
4. **FINISHING无超时** - 可能卡死
5. **缺少非法转换检测** - 状态混乱

### P2 - 中优先级
6. **录音时长边界** - 超时不准确

---

**分析完成时间**: 2026-05-03  
**下一步**: Analysis 3 - 资源管理分析
