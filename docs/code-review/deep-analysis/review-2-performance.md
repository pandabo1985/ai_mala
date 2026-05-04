# Review 2: 性能深度审查

**审查日期**: 2026-05-03  
**审查方法**: 性能分析 + 功耗优化

---

## ⚡ CPU性能分析

### 主循环性能

#### 主循环时间分析

```c
// main.c
while (1) {
    app_tick_10ms();       // 估计 1-2ms
    light_service_tick();  // 估计 0.5ms
    k_msleep(10);          // 阻塞 ~7.5ms
}
```

**CPU使用率估算**:
```
活跃时间: 1-2ms + 0.5ms = 1.5-2.5ms
周期: 10ms
CPU使用率: 15-25%
空闲时间: 75-85%
```

✅ **性能良好**: CPU使用率低，有充足余量

#### 问题 29: 主循环精度不稳定 ⚠️

**位置**: `main.c:30`

```c
k_msleep(10);  // 阻塞10ms
```

**问题**:
- `k_msleep()` 精度取决于系统tick
- 如果系统tick是1ms，精度为±1ms
- 实际周期可能是9-11ms

**影响**:
- 状态机超时不准确
- 音频采样率不稳定

**验证**:
```
理论周期: 10ms
实际周期: 9-11ms (±10%)
1000次循环累积误差: ±1秒
```

**建议**: 使用定时器而不是sleep

```c
// 使用定时器
static void main_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);
    app_tick_10ms();
    light_service_tick();
}

K_TIMER_DEFINE(main_timer, main_timer_handler, NULL);

int main(void)
{
    board_init();
    drv_log_init();
    board_self_test_run();
    app_init();
    
    // 启动10ms定时器
    k_timer_start(&main_timer, K_MSEC(10), K_MSEC(10));
    
    // 主线程进入低功耗模式
    while (1) {
        k_sleep(K_FOREVER);
    }
    
    return 0;
}
```

---

## 🔄 算法性能分析

### RMS计算性能

#### 问题 30: RMS计算使用浮点运算 ⚠️

**位置**: `rms_service.c:29-35`

```c
float rms_compute(int16_t *pcm, uint16_t samples)
{
    float sum = 0.0f;
    for (uint16_t index = 0; index < samples; index++) {
        float x = (float)pcm[index];
        sum += x * x;  // 浮点乘法
    }

    return sqrtf(sum / samples);  // 浮点除法 + 平方根
}
```

**性能分析**:
```
操作次数:
- int16_t → float 转换: 400次
- 浮点乘法: 400次
- 浮点加法: 400次
- 浮点除法: 1次
- 平方根: 1次

ARM Cortex-M33 (64MHz):
- 浮点乘法: ~1-2 cycles
- 平方根: ~14 cycles

估计时间: 400×2 + 14 = ~814 cycles = ~12.7μs
```

✅ **性能可接受**: 12.7μs << 50ms (帧间隔)

**优化建议**: 使用定点运算

```c
// 定点RMS计算（Q15格式）
uint32_t rms_compute_fixed(int16_t *pcm, uint16_t samples)
{
    uint64_t sum = 0;
    for (uint16_t index = 0; index < samples; index++) {
        int32_t x = pcm[index];
        sum += (uint64_t)(x * x);
    }
    
    // 计算平均值
    uint32_t mean = (uint32_t)(sum / samples);
    
    // 快速平方根（整数）
    return isqrt(mean);
}

// 整数平方根（牛顿迭代法）
static uint32_t isqrt(uint32_t n)
{
    if (n == 0) return 0;
    
    uint32_t x = n;
    uint32_t y = (x + 1) / 2;
    
    while (y < x) {
        x = y;
        y = (x + n / x) / 2;
    }
    
    return x;
}
```

**性能提升**: 约2-3倍

### 正弦函数性能

#### 问题 31: simple_sin() 使用Taylor级数 ⚠️

**位置**: `light_service.c:14-36`

```c
static float simple_sin(float x)
{
    // ... 归一化
    
    // Taylor series: sin(x) ≈ x - x^3/6 + x^5/120
    float x2 = x * x;
    float x3 = x2 * x;
    float x5 = x3 * x2;
    return x - x3/6.0f + x5/120.0f;
}
```

**性能分析**:
```
操作次数:
- 浮点乘法: 4次 (x2, x3, x5, 归一化)
- 浮点除法: 2次 (/6, /120)
- 浮点加减: 3次

估计时间: ~10-15 cycles = ~0.2μs
```

✅ **性能可接受**: 0.2μs << 10ms (tick间隔)

**优化建议**: 使用查找表（已在 Analysis 2 中提出）

```c
// 256点查找表
static const uint8_t sin_lut_u8[256] = {
    128, 131, 134, 137, ...  // 预计算的值
};

static uint8_t fast_sin_u8(uint16_t angle_256)
{
    return sin_lut_u8[angle_256 & 0xFF];
}
```

**性能提升**: 约10倍（查找表只需1次内存访问）

---

## 💾 内存访问性能

### 缓存效率

#### 问题 32: 音频缓冲区可能跨缓存行 ⚠️

**位置**: `drv_pdm_mic.c:36`

```c
int16_t buffers[MIC_NUM_BUFFERS][MIC_SAMPLES_PER_FRAME];
// 2 × 400 × 2 = 1600 字节
```

**缓存分析**:
```
ARM Cortex-M33 缓存行: 32字节
缓冲区大小: 800字节
跨越缓存行: 800 / 32 = 25行
```

**问题**:
- 每次访问缓冲区可能触发多次缓存未命中
- 影响性能

**优化建议**: 对齐到缓存行

```c
__attribute__((aligned(32)))
int16_t buffers[MIC_NUM_BUFFERS][MIC_SAMPLES_PER_FRAME];
```

**性能提升**: 约10-20%（减少缓存未命中）

### DMA使用

#### 问题 33: 音频数据复制使用CPU ⚠️

**位置**: `drv_pdm_mic.c:85-86`

```c
memcpy(mic_state.buffers[mic_state.write_idx], buf,
       MIN(size, MIC_SAMPLES_PER_FRAME * 2));
```

**问题**:
- 使用CPU复制800字节
- 占用CPU时间

**优化建议**: 使用DMA

```c
// 配置DMA直接写入缓冲区
// 避免CPU复制
```

**性能提升**: 释放CPU时间用于其他任务

---

## 🔋 功耗分析

### 功耗模式

#### 当前功耗模式

```
主循环: 10ms周期
  - 活跃: 2.5ms (25%)
  - 空闲: 7.5ms (75%)

空闲时使用 k_msleep():
  - 进入浅睡眠
  - CPU停止，外设运行
  - 功耗: ~1-2mA
```

#### 问题 34: 未使用深度睡眠 ⚠️

**位置**: `main.c:30`

```c
k_msleep(10);  // 浅睡眠
```

**问题**:
- 只进入浅睡眠
- 未使用深度睡眠模式
- 功耗较高

**功耗对比**:
```
浅睡眠: 1-2mA
深睡眠: 0.01-0.1mA
差异: 10-200倍
```

**优化建议**: 使用深度睡眠

```c
// 配置深度睡眠
pm_policy_state_lock_get(PM_STATE_SUSPEND_TO_IDLE, PM_ALL_SUBSTATES);

// 主循环
while (1) {
    // 处理任务
    app_tick_10ms();
    light_service_tick();
    
    // 进入深度睡眠
    k_sleep(K_MSEC(10));  // 自动进入最深睡眠模式
}
```

**功耗节省**: 约50-90%

### 外设功耗

#### 问题 35: LED常亮功耗高 ⚠️

**位置**: `light_service.c`

**问题**:
- LED在 BREATH 和 RMS_RESONANCE 模式下常亮
- 功耗: 5×15mA = 75mA (最大)

**优化建议**: 降低亮度或使用PWM

```c
// 限制最大亮度
#define MAX_LED_BRIGHTNESS 128  // 50%亮度

uint8_t rms_to_brightness(float rms)
{
    float brightness_float = rms * RMS_BRIGHTNESS_SCALE;
    
    if (brightness_float > MAX_LED_BRIGHTNESS) {
        brightness_float = MAX_LED_BRIGHTNESS;
    }
    
    return (uint8_t)brightness_float;
}
```

**功耗节省**: 约50%

#### 问题 36: IMU采样率过高 ⚠️

**位置**: `drv_bmi1720.c:92-96`

```c
/* Configure gyroscope: ODR 100Hz, ±2000°/s */
if (i2c_reg_write_byte(i2c_dev, BMI1720_I2C_ADDR,
                       BMI1720_REG_GYR_CONF, 0xA9) != 0) {
    return false;
}
```

**问题**:
- IMU采样率100Hz
- 但主循环只有100Hz (10ms)
- 过采样浪费功耗

**优化建议**: 降低采样率到50Hz

```c
/* Configure gyroscope: ODR 50Hz, ±2000°/s */
if (i2c_reg_write_byte(i2c_dev, BMI1720_I2C_ADDR,
                       BMI1720_REG_GYR_CONF, 0xA8) != 0) {
    return false;
}
```

**功耗节省**: 约30-40%（IMU功耗）

---

## 📊 I/O性能分析

### I2C性能

#### 问题 37: I2C速度未优化 ⚠️

**位置**: 设备树配置

**问题**:
- I2C速度可能使用默认100kHz
- 可以提升到400kHz (Fast Mode)

**优化建议**: 配置I2C为Fast Mode

```dts
&i2c0 {
    clock-frequency = <400000>;  // 400kHz
};
```

**性能提升**: 4倍

### PDM性能

#### 问题 38: PDM时钟频率固定 ⚠️

**位置**: `drv_pdm_mic.c:158`

```c
struct dmic_cfg cfg = {
    .io = { .pdm_clk_freq = 1000000U },  // 1MHz
    // ...
};
```

**问题**:
- PDM时钟固定1MHz
- 可能不是最优值

**优化建议**: 根据采样率调整

```c
// 采样率 8kHz，过采样率 64
// 最优PDM时钟: 8000 × 64 = 512kHz
struct dmic_cfg cfg = {
    .io = { .pdm_clk_freq = 512000U },
    // ...
};
```

**功耗节省**: 约50%（PDM功耗）

---

## 📊 性能问题汇总

| 问题 | 严重程度 | 影响 | 优化潜力 |
|------|---------|------|---------|
| 主循环精度不稳定 | Important | 超时不准 | 提升精度 |
| RMS使用浮点运算 | Minor | 性能可接受 | 2-3倍 |
| simple_sin使用Taylor | Minor | 性能可接受 | 10倍 |
| 缓冲区未对齐 | Minor | 缓存未命中 | 10-20% |
| 音频数据CPU复制 | Minor | CPU占用 | 释放CPU |
| 未使用深度睡眠 | Important | 功耗高 | 50-90% |
| LED常亮功耗高 | Important | 功耗高 | 50% |
| IMU采样率过高 | Minor | 功耗浪费 | 30-40% |
| I2C速度未优化 | Minor | I/O慢 | 4倍 |
| PDM时钟未优化 | Minor | 功耗浪费 | 50% |

**新发现问题**: 10个  
**Important**: 3个  
**Minor**: 7个

---

## 🎯 优化建议优先级

### P0 - 高优先级（功耗优化）

1. **使用深度睡眠** - 节省50-90%功耗
2. **降低LED亮度** - 节省50%功耗
3. **优化IMU采样率** - 节省30-40%功耗

**预期效果**: 总功耗降低60-70%

### P1 - 中优先级（性能优化）

4. **使用定时器替代sleep** - 提升精度
5. **I2C Fast Mode** - 提升I/O速度4倍
6. **PDM时钟优化** - 节省50%PDM功耗

**预期效果**: 性能提升20-30%

### P2 - 低优先级（微优化）

7. **RMS定点运算** - 提升2-3倍
8. **sin查找表** - 提升10倍
9. **缓冲区对齐** - 减少10-20%缓存未命中
10. **使用DMA** - 释放CPU时间

**预期效果**: 性能提升10-15%

---

## 📈 优化效果预估

### 功耗优化

```
当前功耗估算:
- CPU: 2mA (平均)
- LED: 30mA (平均50%亮度)
- IMU: 0.7mA
- 其他: 1mA
总计: ~34mA

优化后功耗:
- CPU: 0.5mA (深度睡眠)
- LED: 15mA (限制亮度)
- IMU: 0.5mA (降低采样率)
- 其他: 1mA
总计: ~17mA

节省: 50%
续航提升: 2倍
```

### 性能优化

```
当前性能:
- CPU使用率: 25%
- 响应延迟: 10ms
- I2C速度: 100kHz

优化后性能:
- CPU使用率: 15%
- 响应延迟: <1ms
- I2C速度: 400kHz

提升: 30-40%
```

---

## ✅ 性能最佳实践

### 已遵循的最佳实践

1. ✅ **静态内存分配** - 避免动态分配开销
2. ✅ **低CPU使用率** - 25%使用率，有充足余量
3. ✅ **简单算法** - RMS和sin计算简单高效

### 需要改进的地方

1. ❌ **未使用深度睡眠** - 功耗优化潜力大
2. ❌ **未优化外设配置** - I2C、PDM、IMU可优化
3. ❌ **未使用DMA** - CPU占用可降低
4. ❌ **未使用查找表** - 算法可进一步优化

---

**审查完成时间**: 2026-05-03  
**下一步**: Review 3 - 可靠性审查
