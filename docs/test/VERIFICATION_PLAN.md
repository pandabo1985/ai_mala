# 代码验证与测试计划

**项目**: 23AB_02 固件验证  
**日期**: 2026-05-12  
**状态**: 待执行

---

## 📋 验证目标

验证固件代码与硬件原理图的一致性，确保所有模块在实际硬件上能够正常工作。

---

## 🎯 验证策略

### 阶段1: 静态验证（无需硬件）✅ 已完成
- ✅ 代码审查
- ✅ 引脚配置对比
- ✅ 编译验证
- ✅ 配置文件检查

### 阶段2: 仿真验证（可选）
- ⏳ QEMU仿真测试
- ⏳ 单元测试

### 阶段3: 硬件验证（需要实际硬件）
- ⏳ 硬件连接测试
- ⏳ 功能测试
- ⏳ 集成测试
- ⏳ 性能测试

---

## 📊 当前验证状态

### ✅ 已完成的验证

| 项目 | 状态 | 结果 |
|------|------|------|
| 代码审查 | ✅ 完成 | 发现2个问题，已修复 |
| 引脚配置对比 | ✅ 完成 | 100%匹配原理图 |
| 编译验证 | ✅ 完成 | 编译成功，无错误 |
| DeviceTree配置 | ✅ 完成 | I2C22冲突已修复 |
| LP6248驱动改进 | ✅ 完成 | 增加错误处理和验证 |

### ⏳ 待完成的验证

| 项目 | 优先级 | 需要资源 | 预计时间 |
|------|--------|----------|----------|
| LP6248数据手册验证 | 🔴 高 | 数据手册 | 2小时 |
| 硬件连接测试 | 🔴 高 | 实际硬件 | 1天 |
| 功能测试 | 🔴 高 | 实际硬件 | 2天 |
| 性能测试 | 🟡 中 | 实际硬件 | 1天 |
| 单元测试编写 | 🟢 低 | - | 3天 |

---

## 🔧 验证方法

### 方法1: 静态代码分析（已完成）

**工具**: 人工审查 + 编译器检查

**验证内容**:
```bash
# 1. 编译检查
./build.sh

# 2. 静态分析（如果有工具）
cppcheck firmware/src/

# 3. 代码规范检查
clang-format --dry-run firmware/src/**/*.c
```

**结果**: ✅ 编译成功，无警告

---

### 方法2: 单元测试（可选，无需硬件）

#### 2.1 创建测试框架

**建议使用**: Unity + CMock (Zephyr支持)

**测试结构**:
```
firmware/tests/
├── unit/
│   ├── test_led.c          # LED驱动单元测试
│   ├── test_imu.c          # IMU驱动单元测试
│   ├── test_fuel_gauge.c   # 电量计驱动单元测试
│   ├── test_pdm.c          # PDM驱动单元测试
│   └── test_nfc.c          # NFC驱动单元测试
├── integration/
│   ├── test_i2c_bus.c      # I2C总线集成测试
│   └── test_power.c        # 电源管理集成测试
└── CMakeLists.txt
```

#### 2.2 示例单元测试

**test_led.c**:
```c
#include <unity.h>
#include "drv_led_strip.h"

void setUp(void) {
    // 测试前初始化
}

void tearDown(void) {
    // 测试后清理
}

void test_led_init_should_succeed(void) {
    bool result = led_strip_init();
    TEST_ASSERT_TRUE(result);
}

void test_led_set_color_should_accept_valid_rgb(void) {
    uint8_t r = 255, g = 128, b = 0;
    bool result = led_strip_set_color(0, r, g, b);
    TEST_ASSERT_TRUE(result);
}

void test_led_set_color_should_reject_invalid_index(void) {
    bool result = led_strip_set_color(100, 255, 255, 255);
    TEST_ASSERT_FALSE(result);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_led_init_should_succeed);
    RUN_TEST(test_led_set_color_should_accept_valid_rgb);
    RUN_TEST(test_led_set_color_should_reject_invalid_index);
    return UNITY_END();
}
```

**运行测试**:
```bash
cd firmware
mkdir -p build_tests
cd build_tests
cmake -DBUILD_TESTING=ON ..
make
ctest --verbose
```

---

### 方法3: 硬件在环测试（需要实际硬件）

#### 3.1 测试环境准备

**必需硬件**:
- ✅ 23AB_02 V2 开发板
- ✅ J-Link 调试器（或其他SWD调试器）
- ✅ USB电源线
- ✅ 万用表
- ✅ 示波器（用于信号验证）
- ✅ 逻辑分析仪（可选，用于I2C/PDM分析）
- ✅ NFC读卡器

**软件工具**:
- ✅ nRF Connect for Desktop
- ✅ J-Link Commander
- ✅ RTT Viewer（查看日志）
- ✅ 串口终端（如果使用UART）

#### 3.2 硬件连接验证

**测试清单**:

```markdown
## 1. 电源测试
- [ ] 测量+BAT电压（应为3.0-4.2V）
- [ ] 测量+3V0电压（应为3.0V ±5%）
- [ ] 测量各外设供电电压
- [ ] 测试无线充电功能（如果有线圈）

## 2. 调试接口测试
- [ ] 连接J-Link到SWD接口
- [ ] 使用nrfjprog检测芯片
- [ ] 烧录固件
- [ ] 验证RTT日志输出

## 3. LED测试
- [ ] 示波器测量P1.12引脚波形
- [ ] 验证单总线时序（T0H/T0L/T1H/T1L）
- [ ] 测试RGB颜色显示
- [ ] 测试亮度调节

## 4. IMU测试
- [ ] 逻辑分析仪捕获I2C_0通信
- [ ] 验证I2C地址0x68
- [ ] 读取芯片ID（应为0x1B）
- [ ] 读取陀螺仪数据（静止时接近0）
- [ ] 旋转设备，验证数据变化
- [ ] 测试双击检测功能

## 5. 电量计测试
- [ ] 逻辑分析仪捕获I2C_1通信
- [ ] 验证I2C地址0x36
- [ ] 读取电压值，与万用表对比（误差<50mV）
- [ ] 读取SOC值（应在0-100%）
- [ ] 连接充电器，验证充电状态检测
- [ ] ⚠️ 需要LP6248数据手册验证寄存器

## 6. PDM麦克风测试
- [ ] 示波器测量P1.06时钟频率（1-3.5MHz）
- [ ] 逻辑分析仪捕获P2.10 PDM数据
- [ ] 录制音频，验证采样率8kHz
- [ ] 测试音频质量
- [ ] 测试不同音量下的响应

## 7. NFC测试
- [ ] 使用NFC读卡器测试
- [ ] 验证13.56MHz频率
- [ ] 读取设备信息
- [ ] 测试识别距离
- [ ] 验证蓝牙配对信息传输

## 8. 功耗测试
- [ ] 测量待机电流
- [ ] 测量工作电流
- [ ] 测量各模块单独工作电流
- [ ] 验证低功耗模式
```

#### 3.3 测试脚本示例

**test_hardware.sh**:
```bash
#!/bin/bash

echo "=== 23AB_02 硬件测试脚本 ==="

# 1. 检测设备
echo "1. 检测nRF54L15..."
nrfjprog --ids
if [ $? -ne 0 ]; then
    echo "❌ 未检测到设备"
    exit 1
fi
echo "✅ 设备检测成功"

# 2. 烧录固件
echo "2. 烧录固件..."
nrfjprog --program build/firmware/zephyr/zephyr.hex --chiperase --verify
if [ $? -ne 0 ]; then
    echo "❌ 烧录失败"
    exit 1
fi
echo "✅ 烧录成功"

# 3. 复位设备
echo "3. 复位设备..."
nrfjprog --reset
sleep 2

# 4. 启动RTT查看日志
echo "4. 启动RTT日志..."
echo "请在另一个终端运行: JLinkRTTClient"
echo ""
echo "预期日志输出:"
echo "  [INF] Board config initialized"
echo "  [INF] LED strip initialized"
echo "  [INF] BMI1720 Chip ID: 0x1B"
echo "  [INF] LP6248 fuel gauge initialized"
echo "  [INF] PDM microphone initialized"
echo "  [INF] NFC initialized"
echo ""
echo "按任意键继续..."
read

echo "✅ 硬件测试准备完成"
```

---

### 方法4: 自动化测试（需要测试夹具）

#### 4.1 测试夹具设计

**功能**:
- 自动供电控制
- I2C总线监控
- GPIO状态检测
- 电压/电流测量

**实现方案**:
```
树莓派 / Arduino
  ├─ GPIO → 控制电源开关
  ├─ I2C → 监控I2C总线
  ├─ ADC → 测量电压
  └─ UART → 读取测试结果
```

#### 4.2 自动化测试脚本

**pytest示例**:
```python
import pytest
import serial
import time

class TestHardware:
    @pytest.fixture
    def device(self):
        # 连接设备
        ser = serial.Serial('/dev/ttyACM0', 115200, timeout=1)
        yield ser
        ser.close()
    
    def test_led_init(self, device):
        """测试LED初始化"""
        device.write(b'test led init\n')
        response = device.readline().decode()
        assert 'LED initialized' in response
    
    def test_imu_chip_id(self, device):
        """测试IMU芯片ID"""
        device.write(b'test imu id\n')
        response = device.readline().decode()
        assert '0x1B' in response
    
    def test_fuel_gauge_voltage(self, device):
        """测试电量计电压读取"""
        device.write(b'test fuel voltage\n')
        response = device.readline().decode()
        voltage = float(response.split(':')[1].strip())
        assert 3000 <= voltage <= 4200  # 3.0V - 4.2V
```

---

## 📚 需要补充的资料

### 🔴 高优先级（阻塞硬件测试）

#### 1. LP6248数据手册 ⚠️ 必需
**用途**: 验证寄存器映射和转换公式

**需要确认的内容**:
- [ ] 寄存器地址（VCELL, SOC, MODE, VERSION, CONFIG）
- [ ] 电压转换公式（LSB值）
- [ ] SOC格式（百分比存储方式）
- [ ] MODE寄存器充电状态位定义
- [ ] CONFIG寄存器初始化值

**获取途径**:
1. 联系硬件供应商
2. 联系芯片制造商
3. 查询分销商网站（Digi-Key, Mouser, Arrow）

**参考文档**: `docs/LP6248_DATASHEET_REQUIREMENTS.md`  
**补充**: 文档内已新增“对外确认清单”和“对外沟通模板”，可直接发供应商或硬件同事。

#### 2. 测试用例文档
**文件**: `docs/test/TEST_CASES.md` ✅ 已创建

**说明**:
- 已覆盖上电冒烟、烧录、启动日志、LED、IMU、LP6248、PDM、NFC、重启稳定性、功耗测试。
- 每个用例包含前置条件、步骤、预期结果、证据和结论字段。
- 可直接作为硬件验证执行清单使用。

#### 3. 硬件测试报告模板
**文件**: `docs/test/HARDWARE_TEST_REPORT_TEMPLATE.md`

### 🟡 中优先级（优化测试流程）

#### 4. 测试环境配置文档
**文件**: `docs/test/TEST_ENVIRONMENT_SETUP.md`

**内容**:
- 硬件连接图
- 软件工具安装步骤
- 调试器配置
- 常见问题排查

#### 5. 性能基准文档
**文件**: `docs/test/PERFORMANCE_BASELINE.md`

**内容**:
- 功耗基准值
- 响应时间基准
- 通信速率基准
- 内存使用基准

#### 6. 故障排查手册
**文件**: `docs/test/TROUBLESHOOTING.md`

**内容**:
- 常见问题及解决方案
- 错误代码对照表
- 调试技巧

### 🟢 低优先级（长期改进）

#### 7. 自动化测试框架
**目录**: `firmware/tests/`

#### 8. CI/CD配置
**文件**: `.github/workflows/test.yml`

#### 9. 测试覆盖率报告
**工具**: gcov + lcov

---

## 🚀 执行计划

### 第一阶段: 准备（1-2天）

**任务**:
1. ✅ 完成代码审查（已完成）
2. ✅ 修复发现的问题（已完成）
3. ⏳ 获取LP6248数据手册
4. ⏳ 准备测试环境
5. ⏳ 编写测试用例

**负责人**: 固件工程师 + 硬件工程师

### 第二阶段: 硬件验证（3-5天）

**任务**:
1. ⏳ 硬件连接测试
2. ⏳ 逐模块功能测试
3. ⏳ 集成测试
4. ⏳ 记录测试结果

**负责人**: 测试工程师

### 第三阶段: 问题修复（根据测试结果）

**任务**:
1. ⏳ 分析测试失败原因
2. ⏳ 修复代码问题
3. ⏳ 回归测试
4. ⏳ 更新文档

**负责人**: 固件工程师

### 第四阶段: 性能优化（可选）

**任务**:
1. ⏳ 功耗优化
2. ⏳ 响应时间优化
3. ⏳ 内存优化
4. ⏳ 性能测试

**负责人**: 固件工程师

---

## 📊 验证检查清单

### 代码质量检查
- [x] 编译无错误
- [x] 编译无警告
- [x] 代码符合规范
- [x] 引脚配置正确
- [ ] 单元测试通过
- [ ] 代码覆盖率>80%

### 硬件兼容性检查
- [x] 引脚配置与原理图一致
- [x] I2C地址正确
- [x] 电源配置正确
- [ ] 时序参数正确
- [ ] 中断配置正确（如果使用）

### 功能完整性检查
- [ ] LED驱动正常
- [ ] IMU数据读取正常
- [ ] 电量计数据准确
- [ ] PDM音频采集正常
- [ ] NFC通信正常
- [ ] 蓝牙功能正常

### 性能指标检查
- [ ] 功耗符合要求
- [ ] 响应时间符合要求
- [ ] 通信速率符合要求
- [ ] 内存使用符合要求

---

## 🎯 成功标准

### 最低标准（MVP）
- ✅ 代码编译通过
- ✅ 引脚配置正确
- ⏳ 所有模块能够初始化
- ⏳ 基本功能可用

### 发布标准
- ⏳ 所有测试用例通过
- ⏳ 无已知严重缺陷
- ⏳ 性能指标达标
- ⏳ 文档完整

### 优秀标准
- ⏳ 代码覆盖率>80%
- ⏳ 自动化测试完整
- ⏳ 性能优于基准
- ⏳ 用户体验优秀

---

## 📝 下一步行动

### 立即执行
1. **获取LP6248数据手册** 🔴
   - 联系硬件供应商
   - 查询芯片制造商网站
   - 预计时间: 1-3天

2. **准备测试环境** 🔴
   - 确认硬件到货时间
   - 准备测试工具
   - 预计时间: 1天

3. **编写测试用例** 🟡
   - 基于功能需求编写
   - 覆盖所有模块
   - 预计时间: 2天

### 硬件到货后
4. **执行硬件测试** 🔴
   - 按照测试清单逐项测试
   - 记录测试结果
   - 预计时间: 3-5天

5. **问题修复和优化** 🟡
   - 根据测试结果修复问题
   - 性能优化
   - 预计时间: 根据问题数量

---

**文档版本**: 1.0  
**创建日期**: 2026-05-12  
**最后更新**: 2026-05-12  
**负责人**: 固件团队
