# Review 3: 修复方案报告

**复审日期**: 2026-05-03  
**复审重点**: 为 Critical 和 Important 问题提供具体修复方案

---

## 🔧 Critical 问题修复方案

### 1. audio_service.c 并发竞态修复

**问题**: 主线程和工作队列线程同时访问 `audio_state`

**修复方案**: 添加互斥锁保护

#### 修复代码

```c
// 在文件顶部添加互斥锁定义
static K_MUTEX_DEFINE(audio_mutex);

// 修改 audio_work_handler
static void audio_work_handler(struct k_work *work)
{
    ARG_UNUSED(work);

    k_mutex_lock(&audio_mutex, K_FOREVER);
    
    if (!audio_state.recording) {
        k_mutex_unlock(&audio_mutex);
        return;
    }

    /* Check if microphone has a new frame */
    if (mic_has_frame()) {
        int16_t *pcm = NULL;
        uint16_t samples = 0;

        if (mic_get_frame(&pcm, &samples)) {
            /* Store frame reference */
            audio_state.current_frame = pcm;
            audio_state.current_samples = samples;
            audio_state.new_frame_available = true;

            /* Update duration and frame count */
            audio_state.frame_count++;
            audio_state.duration_ms = audio_state.frame_count * AUDIO_FRAME_DURATION_MS;
        }
    }
    
    k_mutex_unlock(&audio_mutex);
}

// 修改 audio_has_new_frame
bool audio_has_new_frame(void)
{
    k_mutex_lock(&audio_mutex, K_FOREVER);
    bool result = audio_state.new_frame_available;
    k_mutex_unlock(&audio_mutex);
    return result;
}

// 修改 audio_get_frame
bool audio_get_frame(int16_t **pcm, uint16_t *samples)
{
    if (pcm == NULL || samples == NULL) {
        LOG_ERR("Invalid parameters");
        return false;
    }

    k_mutex_lock(&audio_mutex, K_FOREVER);
    
    if (!audio_state.new_frame_available) {
        k_mutex_unlock(&audio_mutex);
        return false;
    }

    /* Return current frame */
    *pcm = audio_state.current_frame;
    *samples = audio_state.current_samples;

    /* Mark frame as consumed */
    audio_state.new_frame_available = false;
    
    k_mutex_unlock(&audio_mutex);
    return true;
}

// 修改 audio_is_recording
bool audio_is_recording(void)
{
    k_mutex_lock(&audio_mutex, K_FOREVER);
    bool result = audio_state.recording;
    k_mutex_unlock(&audio_mutex);
    return result;
}

// 修改 audio_get_duration_ms
uint32_t audio_get_duration_ms(void)
{
    k_mutex_lock(&audio_mutex, K_FOREVER);
    uint32_t result = audio_state.duration_ms;
    k_mutex_unlock(&audio_mutex);
    return result;
}
```

**验证方法**:
```bash
# 编译验证
west build -b cb23_nrf54l15_nrf54l15_cpuapp

# 运行时验证
# 1. 启动录音
# 2. 同时读取帧数据
# 3. 检查是否有数据损坏或崩溃
```

---

### 2. drv_pdm_mic.c 中断竞态修复

**问题**: 定时器中断和主线程同时访问 `mic_state`

**修复方案**: 使用中断锁保护关键区域

#### 修复代码

```c
// 修改 mic_fake_timer_handler
static void mic_fake_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);
    if (!mic_state.running) {
        return;
    }
    
    // 定时器中断中不需要加锁，因为它是唯一的写入者
    // 但需要确保写入顺序正确
    
    /* Check for buffer overrun */
    if (mic_state.frame_ready) {
        LOG_WRN("Frame overrun - previous frame not consumed");
        return;  /* Drop new frame to prevent overwrite */
    }

    int16_t *buf = mic_state.buffers[mic_state.write_idx];

    /* Generate simple sine-like pattern for testing */
    static uint16_t counter = 0;
    for (int i = 0; i < MIC_SAMPLES_PER_FRAME; i++) {
        buf[i] = (int16_t)((counter + i) % 1000 - 500);
    }
    counter += MIC_SAMPLES_PER_FRAME;

    // 先更新索引，再设置标志位（保证原子性）
    mic_state.write_idx = (mic_state.write_idx + 1) % MIC_NUM_BUFFERS;
    
    // 使用内存屏障确保写入顺序
    __sync_synchronize();
    
    mic_state.frame_ready = true;
}

// 修改 mic_get_frame
bool mic_get_frame(int16_t **pcm, uint16_t *samples)
{
    if (pcm == NULL || samples == NULL) {
        LOG_ERR("Invalid parameters");
        return false;
    }

    // 使用中断锁保护
    unsigned int key = irq_lock();
    
    if (!mic_state.frame_ready) {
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

// 修改 mic_has_frame
bool mic_has_frame(void)
{
    // 读取单个 bool 变量通常是原子的，但为了安全起见使用中断锁
    unsigned int key = irq_lock();
    bool result = mic_state.frame_ready;
    irq_unlock(key);
    return result;
}
```

**验证方法**:
```bash
# 编译验证
west build -b cb23_nrf54l15_nrf54l15_cpuapp

# 运行时验证
# 1. 启动麦克风
# 2. 高频率读取帧数据
# 3. 检查是否有数据错乱
```

---

### 3. 设备树编译失败修复

**问题**: `DEVICE_DT_GET()` 在节点不存在时编译失败

**修复方案**: 添加编译时检查

#### 修复代码 - drv_bmi1720.c

```c
bool imu_init(void)
{
#ifdef CONFIG_BMI1720_FAKE
    /* Fake initialization always succeeds */
    initialized = true;
    fake_imu_reset();
    return true;
#else
    /* Check if device tree node exists */
    #if !DT_NODE_EXISTS(DT_NODELABEL(imu))
        #error "IMU device tree node 'imu' not found. Please add it to your board DTS or enable CONFIG_BMI1720_FAKE."
    #endif
    
    /* Get I2C device from devicetree */
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(imu)));
    if (!device_is_ready(i2c_dev)) {
        return false;
    }

    /* Verify chip ID */
    uint8_t chip_id = 0;
    if (i2c_reg_read_byte(i2c_dev, BMI1720_I2C_ADDR,
                          BMI1720_REG_CHIP_ID, &chip_id) != 0) {
        return false;
    }
    if (chip_id != BMI1720_CHIP_ID_VALUE) {
        return false;
    }

    /* Configure gyroscope: ODR 100Hz, ±2000°/s */
    if (i2c_reg_write_byte(i2c_dev, BMI1720_I2C_ADDR,
                           BMI1720_REG_GYR_CONF, 0xA9) != 0) {
        return false;
    }

    /* Enable INT1: push-pull output, active high */
    if (i2c_reg_write_byte(i2c_dev, BMI1720_I2C_ADDR,
                           BMI1720_REG_INT1_IO_CTRL, 0x0A) != 0) {
        return false;
    }

    initialized = true;
    return true;
#endif
}
```

#### 修复代码 - drv_fuel_gauge.c

```c
bool fuel_gauge_init(void)
{
#ifdef CONFIG_FUEL_GAUGE_FAKE
    initialized = true;
    fake_soc = 100;
    return true;
#else
    /* Check if device tree node exists */
    #if !DT_NODE_EXISTS(DT_NODELABEL(fuel_gauge))
        #error "Fuel gauge device tree node 'fuel_gauge' not found. Please add it to your board DTS or enable CONFIG_FUEL_GAUGE_FAKE."
    #endif
    
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(fuel_gauge)));
    if (!device_is_ready(i2c_dev)) {
        return false;
    }

    uint8_t buf[2];
    if (i2c_burst_read(i2c_dev, LP6248_I2C_ADDR,
                       LP6248_REG_VERSION, buf, 2) != 0) {
        return false;
    }

    uint16_t config = 0x0010;
    uint8_t config_buf[2];
    config_buf[0] = config & 0xFF;
    config_buf[1] = (config >> 8) & 0xFF;
    
    if (i2c_burst_write(i2c_dev, LP6248_I2C_ADDR,
                        LP6248_REG_CONFIG, config_buf, 2) != 0) {
        return false;
    }

    initialized = true;
    return true;
#endif
}
```

**验证方法**:
```bash
# 在缺少设备树节点的平台编译
west build -b nrf52840dk_nrf52840

# 应该看到清晰的错误信息
```

---

### 4. 字节序问题修复

**问题**: 直接位操作假设小端序

**修复方案**: 使用 Zephyr 字节序 API

#### 修复代码 - drv_bmi1720.c

```c
#include <zephyr/sys/byteorder.h>

bool imu_read_gyro(float *gx, float *gy, float *gz)
{
    if (!initialized || gx == NULL || gy == NULL || gz == NULL) {
        return false;
    }

#ifdef CONFIG_BMI1720_FAKE
    /* Return fake gyro values */
    *gx = fake_gyro_x;
    *gy = fake_gyro_y;
    *gz = fake_gyro_z;
    return true;
#else
    /* Read 6 bytes of gyro data (X, Y, Z as 16-bit values) */
    uint8_t buf[6];
    if (i2c_burst_read(i2c_dev, BMI1720_I2C_ADDR,
                       BMI1720_REG_GYR_DATA_X, buf, 6) != 0) {
        return false;
    }

    /* Convert raw data to deg/s using little-endian conversion */
    int16_t raw_x = sys_get_le16(&buf[0]);
    int16_t raw_y = sys_get_le16(&buf[2]);
    int16_t raw_z = sys_get_le16(&buf[4]);

    *gx = (float)raw_x / GYRO_SENSITIVITY;
    *gy = (float)raw_y / GYRO_SENSITIVITY;
    *gz = (float)raw_z / GYRO_SENSITIVITY;

    return true;
#endif
}
```

#### 修复代码 - drv_fuel_gauge.c

```c
#include <zephyr/sys/byteorder.h>

bool fuel_gauge_init(void)
{
#ifdef CONFIG_FUEL_GAUGE_FAKE
    initialized = true;
    fake_soc = 100;
    return true;
#else
    #if !DT_NODE_EXISTS(DT_NODELABEL(fuel_gauge))
        #error "Fuel gauge device tree node 'fuel_gauge' not found."
    #endif
    
    i2c_dev = DEVICE_DT_GET(DT_BUS(DT_NODELABEL(fuel_gauge)));
    if (!device_is_ready(i2c_dev)) {
        return false;
    }

    uint8_t buf[2];
    if (i2c_burst_read(i2c_dev, LP6248_I2C_ADDR,
                       LP6248_REG_VERSION, buf, 2) != 0) {
        return false;
    }
    uint16_t version = sys_get_le16(buf);

    // 使用字节序转换写入配置
    uint16_t config = 0x0010;
    uint8_t config_buf[2];
    sys_put_le16(config, config_buf);
    
    if (i2c_burst_write(i2c_dev, LP6248_I2C_ADDR,
                        LP6248_REG_CONFIG, config_buf, 2) != 0) {
        return false;
    }

    initialized = true;
    return true;
#endif
}

uint8_t fuel_gauge_get_soc(void)
{
    if (!initialized) {
        return 0;
    }
#ifdef CONFIG_FUEL_GAUGE_FAKE
    return fake_soc;
#else
    uint8_t buf[2];
    if (i2c_burst_read(i2c_dev, LP6248_I2C_ADDR,
                       LP6248_REG_SOC, buf, 2) != 0) {
        return 0;
    }
    uint16_t soc_raw = sys_get_le16(buf);
    return (uint8_t)(soc_raw >> 8);
#endif
}

uint16_t fuel_gauge_get_voltage_mv(void)
{
    if (!initialized) {
        return 0;
    }
#ifdef CONFIG_FUEL_GAUGE_FAKE
    return 3700;
#else
    uint8_t buf[2];
    if (i2c_burst_read(i2c_dev, LP6248_I2C_ADDR,
                       LP6248_REG_VCELL, buf, 2) != 0) {
        return 0;
    }
    uint16_t vcell = sys_get_le16(buf);
    // 使用 64 位避免溢出
    return (uint16_t)((vcell * 78125ULL) / 1000000ULL);
#endif
}
```

**验证方法**:
```bash
# 在大端序平台编译和测试（如果有的话）
# 或使用字节序转换测试
```

---

## 🔧 Important 问题修复方案

### 5. 逻辑未实现修复

**问题**: 非测试模式下 motion service 调用未实现

**修复方案**: 实现真实的 motion service 调用

#### 修复代码 - app_state_machine.c

```c
static void handle_idle_state(void)
{
#ifdef CONFIG_ZTEST
    bool double_tap = fake_motion_get_double_tap();
#else
    // 实现真实的 motion service 调用
    motion_service_update();  // 更新运动状态
    bool double_tap = motion_get_double_tap();
#endif

    if (double_tap) {
        state_transition(APP_CONFIRM_WINDOW);
    }
}

static void handle_confirm_window_state(void)
{
    uint32_t elapsed_ticks = g_app_ctx.tick_counter - g_app_ctx.state_enter_tick;

#ifdef CONFIG_ZTEST
    float delta_angle = fake_motion_get_delta_angle();
#else
    // 实现真实的 motion service 调用
    motion_service_update();  // 更新运动状态
    float delta_angle = motion_get_delta_angle_deg();
    
    // 检查反向旋转
    if (motion_has_reverse_rotation()) {
        log_info("[APP] Reverse rotation detected, canceling");
        state_transition(APP_IDLE);
        return;
    }
#endif

    g_app_ctx.integrated_angle_deg += delta_angle;

    /* Check for rotation confirmation */
    if (g_app_ctx.integrated_angle_deg >= CONFIRM_ROTATION_THRESHOLD_DEG) {
        state_transition(APP_RECORDING);
        return;
    }

    /* Check for timeout */
    if (elapsed_ticks >= CONFIRM_WINDOW_TIMEOUT_TICKS) {
        state_transition(APP_IDLE);
    }
}
```

**注意**: 需要在 `app_init()` 中初始化 motion service:

```c
void app_init(void)
{
    g_app_ctx.state = APP_IDLE;
    g_app_ctx.state_enter_tick = 0;
    g_app_ctx.integrated_angle_deg = 0.0f;
    g_app_ctx.tick_counter = 0;

    /* Initialize services */
    audio_service_init();
    export_service_init();
    
#ifndef CONFIG_ZTEST
    // 初始化 motion service
    if (!motion_service_init()) {
        log_error("[APP] Failed to initialize motion service");
    }
#endif

    log_info("[APP] State machine init ok");
}
```

---

### 6. 数学函数精度验证

**问题**: `simple_sin()` 精度未验证

**修复方案**: 添加单元测试或使用查找表

#### 方案 A: 添加单元测试

```c
// 在 tests/unit/light_service/ 中添加测试
#include <ztest.h>
#include <math.h>

// 从 light_service.c 复制 simple_sin 函数
static float simple_sin(float x) { /* ... */ }

ZTEST(light_service, test_simple_sin_accuracy)
{
    const float PI = 3.14159265f;
    float test_angles[] = {
        0.0f, PI/6, PI/4, PI/3, PI/2,
        PI, 3*PI/2, 2*PI
    };
    
    for (int i = 0; i < 8; i++) {
        float angle = test_angles[i];
        float expected = sinf(angle);
        float actual = simple_sin(angle);
        float error = fabsf(expected - actual);
        
        // 允许 1% 误差
        zassert_true(error < 0.01f,
                    "sin(%.4f): expected=%.4f, actual=%.4f, error=%.4f",
                    angle, expected, actual, error);
    }
}
```

#### 方案 B: 使用查找表（推荐）

```c
// 在 light_service.c 中
/* 256-point sine lookup table (0 to 2*PI) */
static const float sin_lut[256] = {
    0.0000f, 0.0245f, 0.0491f, 0.0736f, 0.0980f, 0.1224f, 0.1467f, 0.1710f,
    // ... 省略中间值 ...
    -0.0245f
};

static float simple_sin(float x)
{
    const float TWO_PI = 6.28318531f;
    
    /* Normalize to [0, 2*PI] */
    while (x < 0) x += TWO_PI;
    while (x > TWO_PI) x -= TWO_PI;
    
    /* Map to [0, 255] */
    int index = (int)((x / TWO_PI) * 256.0f);
    if (index >= 256) index = 255;
    
    return sin_lut[index];
}
```

**生成查找表的 Python 脚本**:
```python
import math

print("static const float sin_lut[256] = {")
for i in range(256):
    angle = (i / 256.0) * 2 * math.pi
    value = math.sin(angle)
    if i % 8 == 0:
        print("    ", end="")
    print(f"{value:.4f}f", end="")
    if i < 255:
        print(", ", end="")
    if (i + 1) % 8 == 0:
        print()
print("\n};")
```

---

### 7. 角度积分漂移修复

**问题**: 陀螺仪漂移累积

**修复方案**: 添加零点校准

#### 修复代码 - motion_service.c

```c
/* Motion tracking state */
static struct {
    bool initialized;
    float angle_deg;              /* Accumulated rotation angle */
    float last_gyro_z;            /* Previous gyro Z value */
    bool has_reverse_rotation;    /* Reverse rotation detected flag */
    bool last_direction_positive; /* Last rotation direction */
    bool direction_initialized;   /* Has direction been set */
    float gyro_z_bias;            /* Gyro Z-axis bias (drift) */
    uint32_t calibration_samples; /* Calibration sample count */
} motion_state = {
    .initialized = false,
    .angle_deg = 0.0f,
    .last_gyro_z = 0.0f,
    .has_reverse_rotation = false,
    .last_direction_positive = true,
    .direction_initialized = false,
    .gyro_z_bias = 0.0f,
    .calibration_samples = 0,
};

/* Calibration parameters */
#define CALIBRATION_SAMPLES 100  /* 100 samples = 1 second */

bool motion_service_init(void)
{
    if (!imu_init()) {
        return false;
    }

    motion_state.initialized = true;
    motion_state.angle_deg = 0.0f;
    motion_state.last_gyro_z = 0.0f;
    motion_state.has_reverse_rotation = false;
    motion_state.last_direction_positive = true;
    motion_state.direction_initialized = false;
    motion_state.gyro_z_bias = 0.0f;
    motion_state.calibration_samples = 0;

    return true;
}

void motion_service_update(void)
{
    if (!motion_state.initialized) {
        return;
    }

    float gx, gy, gz;
    if (!imu_read_gyro(&gx, &gy, &gz)) {
        return;
    }

    /* Calibration phase: collect samples to estimate bias */
    if (motion_state.calibration_samples < CALIBRATION_SAMPLES) {
        motion_state.gyro_z_bias += gz;
        motion_state.calibration_samples++;
        
        if (motion_state.calibration_samples == CALIBRATION_SAMPLES) {
            motion_state.gyro_z_bias /= CALIBRATION_SAMPLES;
            // Log calibration result
        }
        return;
    }

    /* Remove bias */
    gz -= motion_state.gyro_z_bias;

    /* Integrate gyro Z-axis to get rotation angle */
    float delta_angle = gz * MOTION_UPDATE_DT_SEC;
    motion_state.angle_deg += delta_angle;

    /* Detect reverse rotation (sign change) */
    if (simple_fabs(gz) > GYRO_THRESHOLD) {
        bool current_direction_positive = (gz > 0.0f);

        if (motion_state.direction_initialized) {
            /* Check for direction reversal */
            if (current_direction_positive != motion_state.last_direction_positive) {
                motion_state.has_reverse_rotation = true;
            }
        } else {
            /* Initialize direction on first significant rotation */
            motion_state.direction_initialized = true;
        }

        motion_state.last_direction_positive = current_direction_positive;
    }

    motion_state.last_gyro_z = gz;
}

void motion_reset_angle(void)
{
    motion_state.angle_deg = 0.0f;
    motion_state.has_reverse_rotation = false;
    motion_state.direction_initialized = false;
    // 不重置 bias，保留校准结果
}
```

---

## 📊 修复优先级总结

### 立即修复（今天）
1. ✅ audio_service 并发
2. ✅ drv_pdm_mic 并发

### 本周修复
3. ✅ 设备树编译
4. ✅ 字节序问题
5. ✅ 逻辑未实现

### 下周修复
6. ✅ 数学函数精度
7. ✅ 角度积分漂移

---

**复审完成时间**: 2026-05-03  
**所有修复方案已提供**: 可直接应用到代码中
