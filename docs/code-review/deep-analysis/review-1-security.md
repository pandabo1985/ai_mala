# Review 1: 安全性深度审查

**审查日期**: 2026-05-03  
**审查方法**: OWASP嵌入式安全标准 + MISRA C规则

---

## 🛡️ 缓冲区安全审查

### 缓冲区溢出检测

#### 问题 20: 数组索引未验证 🔴

**位置**: `export_service.c:79`

```c
void export_mark_event(const char *event_name)
{
    if (!export_state.initialized || event_name == NULL) {
        return;
    }

    if (export_state.event_count < EXPORT_EVENT_BUFFER_SIZE) {
        export_event_t *event = &export_state.events[export_state.event_count];
        strncpy(event->name, event_name, sizeof(event->name) - 1);
        event->name[sizeof(event->name) - 1] = '\0';
        event->timestamp_ms = export_state.tick_counter * 10;
        export_state.event_count++;
    }
}
```

**问题**: 
- `event_name` 长度未验证
- 如果 `event_name` 超过31字节，会被截断
- 虽然使用了 `strncpy`，但没有告警

**安全性**: ✅ 安全（使用了 strncpy 和手动添加 null）

**建议**: 添加长度检查和告警

```c
void export_mark_event(const char *event_name)
{
    if (!export_state.initialized || event_name == NULL) {
        return;
    }
    
    // 检查长度
    size_t len = strlen(event_name);
    if (len >= sizeof(export_event_t::name)) {
        LOG_WRN("Event name too long: %zu chars (max %zu)", 
                len, sizeof(export_event_t::name) - 1);
    }

    if (export_state.event_count < EXPORT_EVENT_BUFFER_SIZE) {
        export_event_t *event = &export_state.events[export_state.event_count];
        strncpy(event->name, event_name, sizeof(event->name) - 1);
        event->name[sizeof(event->name) - 1] = '\0';
        event->timestamp_ms = export_state.tick_counter * 10;
        export_state.event_count++;
    }
}
```

#### 问题 21: 音频缓冲区索引无边界检查 🔴

**位置**: `drv_pdm_mic.c:218`

```c
bool mic_get_frame(int16_t **pcm, uint16_t *samples)
{
    // ...
    
    /* Return pointer to read buffer */
    *pcm = mic_state.buffers[mic_state.read_idx];  // 无边界检查
    *samples = MIC_SAMPLES_PER_FRAME;

    /* Advance read index */
    mic_state.read_idx = (mic_state.read_idx + 1) % MIC_NUM_BUFFERS;
    
    return true;
}
```

**问题**:
- `read_idx` 可能被破坏（内存损坏）
- 没有边界检查
- 可能导致缓冲区溢出

**修复**:
```c
bool mic_get_frame(int16_t **pcm, uint16_t *samples)
{
    if (pcm == NULL || samples == NULL) {
        LOG_ERR("Invalid parameters");
        return false;
    }

    unsigned int key = irq_lock();
    
    if (!mic_state.frame_ready) {
        irq_unlock(key);
        return false;
    }
    
    // 边界检查
    if (mic_state.read_idx >= MIC_NUM_BUFFERS) {
        LOG_ERR("Invalid read_idx: %u", mic_state.read_idx);
        mic_state.read_idx = 0;  // 恢复
        irq_unlock(key);
        return false;
    }

    /* Return pointer to read buffer */
    *pcm = mic_state.buffers[mic_state.read_idx];
    *samples = MIC_SAMPLES_PER_FRAME;

    /* Advance read index and clear frame ready flag */
    mic_state.read_idx = (mic_state.read_idx + 1) % MIC_NUM_BUFFERS;
    mic_state.frame_ready = false;
    
    irq_unlock(key);
    return true;
}
```

---

## 🔢 整数安全审查

### 整数溢出检测

#### 问题 22: tick_counter 溢出 ⚠️

**位置**: `app_state_machine.c:62`

```c
void app_tick_10ms(void)
{
    g_app_ctx.tick_counter++;  // uint32_t 溢出
    
    // ...
}
```

**溢出分析**:
```
uint32_t 最大值: 4,294,967,295
每10ms增加1
溢出时间: 4,294,967,295 × 10ms = 42,949,672,950ms
         = 497天

结论: 497天后溢出
```

**问题**:
- 497天后 `tick_counter` 溢出回到0
- 所有基于 `tick_counter` 的时间计算会出错
- `elapsed_ticks` 计算会出错

**场景**:
```
T0: tick_counter = 4,294,967,290
T1: 进入 CONFIRM_WINDOW 状态
    state_enter_tick = 4,294,967,290
T2: tick_counter = 4,294,967,295
T3: tick_counter = 0 (溢出)
T4: elapsed_ticks = 0 - 4,294,967,290 = 负数（但是uint32_t，变成很大的正数）
T5: elapsed_ticks >= CONFIRM_WINDOW_TIMEOUT_TICKS (立即超时)
```

**修复**:
```c
static void handle_confirm_window_state(void)
{
    // 使用安全的时间差计算
    uint32_t elapsed_ticks;
    if (g_app_ctx.tick_counter >= g_app_ctx.state_enter_tick) {
        elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;
    } else {
        // 溢出情况
        elapsed_ticks = (UINT32_MAX - g_app_ctx.state_enter_tick) + g_app_ctx.tick_counter + 1;
    }
    
    // ... 使用 elapsed_ticks
}
```

**或者使用 Zephyr 的时间 API**:
```c
// 使用 k_uptime_get_32() 替代 tick_counter
uint32_t state_enter_time_ms;

void state_transition(app_state_t new_state)
{
    // ...
    state_enter_time_ms = k_uptime_get_32();
}

static void handle_confirm_window_state(void)
{
    uint32_t elapsed_ms = k_uptime_get_32() - state_enter_time_ms;
    uint32_t elapsed_ticks = elapsed_ms / 10;
    
    // ... 使用 elapsed_ticks
}
```

#### 问题 23: 音频字节数计算溢出 ⚠️

**位置**: `app_state_machine.c:136`

```c
uint32_t duration_ms = audio_get_duration_ms();
uint32_t bytes = duration_ms * 8 * 2;  // 可能溢出
```

**溢出分析**:
```
duration_ms 最大值: 10,000 (10秒)
bytes = 10,000 × 8 × 2 = 160,000

uint32_t 最大值: 4,294,967,295
结论: 不会溢出

但如果 duration_ms 增加到 268,435,455ms (74小时)
bytes = 268,435,455 × 8 × 2 = 4,294,967,280 (接近溢出)
```

**当前状态**: ✅ 安全（10秒录音不会溢出）

**建议**: 添加溢出检查

```c
uint32_t duration_ms = audio_get_duration_ms();
uint64_t bytes_64 = (uint64_t)duration_ms * 8 * 2;
if (bytes_64 > UINT32_MAX) {
    LOG_ERR("Audio bytes overflow");
    bytes_64 = UINT32_MAX;
}
uint32_t bytes = (uint32_t)bytes_64;
```

#### 问题 24: RMS计算溢出 ⚠️

**位置**: `rms_service.c:29-35`

```c
float rms_compute(int16_t *pcm, uint16_t samples)
{
    // ...
    
    float sum = 0.0f;
    for (uint16_t index = 0; index < samples; index++) {
        float x = (float)pcm[index];
        sum += x * x;  // 可能溢出
    }

    return sqrtf(sum / samples);
}
```

**溢出分析**:
```
int16_t 范围: -32768 ~ 32767
x * x 最大值: 32768² = 1,073,741,824
samples = 400
sum 最大值: 1,073,741,824 × 400 = 429,496,729,600

float 最大值: 3.4 × 10³⁸
结论: 不会溢出
```

**当前状态**: ✅ 安全（float 范围足够）

---

## 🔒 空指针解引用审查

### 空指针检查

#### 问题 25: 函数参数空指针检查不完整 ⚠️

**位置**: `rms_service.c:23-27`

```c
float rms_compute(int16_t *pcm, uint16_t samples)
{
    if (pcm == NULL || samples == 0) {
        return 0.0f;
    }
    
    // ... 使用 pcm
}
```

✅ **有空指针检查**

**位置**: `motion_service.c:125-129`

```c
bool imu_read_gyro(float *gx, float *gy, float *gz)
{
    if (!initialized || gx == NULL || gy == NULL || gz == NULL) {
        return false;
    }
    
    // ... 使用 gx, gy, gz
}
```

✅ **有空指针检查**

**位置**: `audio_service.c:166-175`

```c
bool audio_get_frame(int16_t **pcm, uint16_t *samples)
{
    if (!audio_state.new_frame_available) {
        return false;  // ❌ 没有检查 pcm 和 samples
    }

    if (pcm == NULL || samples == NULL) {  // ✅ 后面才检查
        LOG_ERR("Invalid parameters");
        return false;
    }
    
    // ...
}
```

**问题**: 空指针检查顺序不对

**修复**: 先检查参数，再检查状态

```c
bool audio_get_frame(int16_t **pcm, uint16_t *samples)
{
    // 先检查参数
    if (pcm == NULL || samples == NULL) {
        LOG_ERR("Invalid parameters");
        return false;
    }

    // 再检查状态
    if (!audio_state.new_frame_available) {
        return false;
    }
    
    // ...
}
```

---

## 🔐 未初始化变量审查

### 初始化检查

#### 问题 26: 局部变量可能未初始化 ⚠️

**位置**: `drv_bmi1720.c:138-155`

```c
bool imu_read_gyro(float *gx, float *gy, float *gz)
{
    // ...
    
#else
    /* Read 6 bytes of gyro data */
    uint8_t buf[6];  // 未初始化
    if (i2c_burst_read(i2c_dev, BMI1720_I2C_ADDR,
                       BMI1720_REG_GYR_DATA_X, buf, 6) != 0) {
        return false;  // 如果失败，buf 未初始化
    }

    /* Convert raw data to deg/s */
    int16_t raw_x = (int16_t)((buf[1] << 8) | buf[0]);  // 使用可能未初始化的 buf
    // ...
#endif
}
```

**问题**:
- 如果 `i2c_burst_read` 失败，`buf` 未初始化
- 但代码会 `return false`，不会使用 `buf`

**当前状态**: ✅ 安全（失败时不使用）

**建议**: 初始化为0以防万一

```c
uint8_t buf[6] = {0};
```

---

## 🔍 输入验证审查

### 外部输入验证

#### 问题 27: I2C读取数据未验证 ⚠️

**位置**: `drv_bmi1720.c:82-90`

```c
/* Verify chip ID */
uint8_t chip_id = 0;
if (i2c_reg_read_byte(i2c_dev, BMI1720_I2C_ADDR,
                      BMI1720_REG_CHIP_ID, &chip_id) != 0) {
    return false;
}
if (chip_id != BMI1720_CHIP_ID_VALUE) {
    return false;  // ✅ 验证了芯片ID
}
```

✅ **有输入验证**

#### 问题 28: 陀螺仪数据范围未验证 ⚠️

**位置**: `motion_service.c:66-69`

```c
float gx, gy, gz;
if (!imu_read_gyro(&gx, &gy, &gz)) {
    return;
}

// 直接使用 gz，没有验证范围
float delta_angle = gz * MOTION_UPDATE_DT_SEC;
```

**问题**:
- 陀螺仪数据可能异常（硬件故障）
- 没有范围检查
- 可能导致角度计算错误

**建议**:
```c
float gx, gy, gz;
if (!imu_read_gyro(&gx, &gy, &gz)) {
    return;
}

// 验证范围（±2000 deg/s）
if (simple_fabs(gz) > 2000.0f) {
    LOG_WRN("Gyro Z out of range: %.2f", gz);
    return;  // 忽略异常数据
}

float delta_angle = gz * MOTION_UPDATE_DT_SEC;
```

---

## 🔐 加密和认证审查

### 数据保护

**当前状态**: 
- ❌ 无数据加密
- ❌ 无设备认证
- ❌ 无固件签名验证

**建议**: 
- 如果需要安全性，添加：
  1. BLE配对和加密
  2. 固件签名验证
  3. 敏感数据加密存储

**当前风险**: ⚠️ 低（本地设备，无网络）

---

## 📊 安全问题汇总

| 问题 | 严重程度 | CVSS评分 | 位置 |
|------|---------|---------|------|
| 数组索引未验证 | Minor | 3.0 | export_service.c:79 |
| 音频缓冲区无边界检查 | Critical | 7.5 | drv_pdm_mic.c:218 |
| tick_counter溢出 | Important | 5.0 | app_state_machine.c:62 |
| 音频字节数溢出 | Minor | 3.0 | app_state_machine.c:136 |
| RMS计算溢出 | Minor | 2.0 | rms_service.c:29 |
| 空指针检查顺序 | Minor | 3.0 | audio_service.c:166 |
| 局部变量未初始化 | Minor | 2.0 | drv_bmi1720.c:138 |
| 陀螺仪数据未验证 | Important | 4.5 | motion_service.c:66 |

**新发现问题**: 8个  
**Critical**: 1个  
**Important**: 2个  
**Minor**: 5个

---

## 🎯 修复建议优先级

### P0 - 立即修复
1. **音频缓冲区无边界检查** - 可能导致缓冲区溢出

### P1 - 高优先级
2. **tick_counter溢出** - 497天后系统异常
3. **陀螺仪数据未验证** - 硬件故障时异常

### P2 - 中优先级
4. **空指针检查顺序** - 代码质量问题
5. **数组索引未验证** - 潜在风险

### P3 - 低优先级
6. **音频字节数溢出** - 当前配置安全
7. **RMS计算溢出** - float范围足够
8. **局部变量未初始化** - 当前代码安全

---

## ✅ 安全最佳实践

### 已遵循的最佳实践

1. ✅ **使用 strncpy** - 防止缓冲区溢出
2. ✅ **空指针检查** - 大部分函数有检查
3. ✅ **输入验证** - 芯片ID验证
4. ✅ **边界检查** - 部分数组访问有检查

### 需要改进的地方

1. ❌ **缺少全面的边界检查** - 数组索引需要验证
2. ❌ **缺少整数溢出保护** - tick_counter需要处理
3. ❌ **缺少输入范围验证** - 传感器数据需要验证
4. ❌ **缺少加密和认证** - 如果需要安全性

---

**审查完成时间**: 2026-05-03  
**下一步**: Review 2 - 性能审查
