# LP6248数据手册验证需求文档

**芯片型号**: LP6248  
**用途**: 单节锂电池电量计  
**I2C地址**: 0x36 (已确认)  
**I2C总线**: I2C_1 (P1.08 SCL / P1.07 SDA)  
**文档状态**: ⚠️ 需要获取官方数据手册

---

## 1. 为什么需要数据手册

### 当前问题

固件中LP6248驱动的实现基于**常见电量计芯片的通用寄存器映射**（如MAX17048/MAX17043），但**未经LP6248官方数据手册验证**。这可能导致：

1. **寄存器地址错误** - 读取到错误的数据或无效数据
2. **转换公式错误** - 电压/电量显示不准确
3. **状态位定义错误** - 充电状态判断错误
4. **初始化配置错误** - 芯片工作异常

### 风险评估

- 🔴 **高风险**: 如果寄存器映射完全错误，电量计功能将完全失效
- 🟡 **中风险**: 如果转换公式错误，电量显示不准确但不会崩溃
- 🟢 **低风险**: 代码已实现完善的错误处理，I2C失败不会导致系统崩溃

---

## 2. 对外确认清单（建议直接发给供应商/硬件同事）

在正式上板验证前，建议先把下面 5 个问题一次性确认，避免反复来回：

1. `VCELL`、`SOC`、`MODE/STATUS`、`VERSION`、`CONFIG` 的准确寄存器地址分别是多少？
2. 电压寄存器的字节序、位宽、LSB 分辨率分别是什么？
3. `SOC` 的编码格式是什么？是整数百分比、定点数，还是高低字节组合格式？
4. 充电状态位位于哪个寄存器的哪一位？其逻辑是 `1=充电` 还是 `0=充电`？
5. 上电后的推荐初始化寄存器值是什么？是否存在必须写入的配置项？

如果对方只能提供截图，也至少要拿到寄存器表、VCELL 说明页、SOC 说明页、状态位说明页、配置寄存器说明页。

---

## 3. 需要验证的具体内容

### 2.1 寄存器地址映射

**文件位置**: `firmware/src/drivers/drv_fuel_gauge.c`  
**代码行数**: 第19-23行

```c
/* LP6248 寄存器定义 - ⚠️ REQUIRES DATASHEET VERIFICATION */
#define LP6248_REG_VCELL         0x02  /* Voltage register (assumed) */
#define LP6248_REG_SOC           0x04  /* State of Charge register (assumed) */
#define LP6248_REG_MODE          0x06  /* Mode/Status register (assumed) */
#define LP6248_REG_VERSION       0x08  /* Chip version register (assumed) */
#define LP6248_REG_CONFIG        0x0C  /* Configuration register (assumed) */
```

**需要从数据手册确认**:

| 寄存器名称 | 当前假设地址 | 需要确认的信息 |
|-----------|-------------|---------------|
| VCELL (电压) | 0x02 | ✓ 实际寄存器地址<br>✓ 数据格式（16位/8位）<br>✓ 字节序（大端/小端） |
| SOC (电量百分比) | 0x04 | ✓ 实际寄存器地址<br>✓ 数据格式<br>✓ 百分比存储方式 |
| MODE (模式/状态) | 0x06 | ✓ 实际寄存器地址<br>✓ 各位定义<br>✓ 充电状态位 |
| VERSION (版本) | 0x08 | ✓ 实际寄存器地址<br>✓ 预期版本号 |
| CONFIG (配置) | 0x0C | ✓ 实际寄存器地址<br>✓ 初始化值<br>✓ 各位功能 |

**验证方法**:
1. 在数据手册中查找"Register Map"或"寄存器映射表"章节
2. 对比每个寄存器的地址
3. 如果地址不同，修改`#define`定义

---

### 2.2 电压转换公式

**文件位置**: `firmware/src/drivers/drv_fuel_gauge.c`  
**代码行数**: 第26-27行，第149-158行

```c
/* Conversion constants - ⚠️ REQUIRES DATASHEET VERIFICATION */
#define LP6248_VCELL_LSB_UV      78125  /* Assumed: 78.125 µV per LSB (like MAX17048) */
#define LP6248_VCELL_DIVISOR     1000000

// 使用位置：
uint32_t voltage_uv = ((uint32_t)vcell * LP6248_VCELL_LSB_UV) / LP6248_VCELL_DIVISOR;
uint16_t voltage_mv = (uint16_t)voltage_uv;
```

**需要从数据手册确认**:

1. **VCELL寄存器的LSB值** (每个最低有效位代表多少电压)
   - 当前假设: 78.125 µV/LSB (0.078125 mV/LSB)
   - 常见值: 78.125 µV, 1.25 mV, 2.5 mV 等

2. **数据格式**
   - 16位原始值？
   - 是否需要移位？
   - 是否有符号？

3. **测量范围**
   - 最小电压
   - 最大电压
   - 分辨率

**验证方法**:
1. 在数据手册中查找"VCELL Register"或"Voltage Measurement"章节
2. 查找"LSB"、"Resolution"或"分辨率"相关说明
3. 计算公式: `实际电压(mV) = 原始值 × LSB值`

**示例**:
```
如果数据手册说明: "VCELL LSB = 1.25 mV"
则修改为:
#define LP6248_VCELL_LSB_UV      1250  /* 1.25 mV = 1250 µV */
```

---

### 2.3 SOC (电量百分比) 格式

**文件位置**: `firmware/src/drivers/drv_fuel_gauge.c`  
**代码行数**: 第118-132行

```c
uint8_t fuel_gauge_get_soc(void)
{
    uint16_t soc_raw = 0;
    int ret = lp6248_read_reg16(LP6248_REG_SOC, &soc_raw);
    
    /* Assume MSB contains percentage (0-100) - ⚠️ needs verification */
    uint8_t soc = (uint8_t)(soc_raw >> 8);
    
    /* Sanity check: SOC should be 0-100% */
    if (soc > 100) {
        LOG_ERR("Invalid SOC value: %u%% (raw: 0x%04X)", soc, soc_raw);
        return last_valid_soc;
    }
    return soc;
}
```

**需要从数据手册确认**:

1. **SOC数据格式**
   - 当前假设: 16位寄存器，高8位是百分比(0-100)
   - 可能的格式:
     - 直接百分比: 0-100
     - 带小数: 0-25600 (表示0.00%-100.00%)
     - 其他格式

2. **数据位置**
   - 在高字节(MSB)？
   - 在低字节(LSB)？
   - 需要移位？

**验证方法**:
1. 在数据手册中查找"SOC Register"或"State of Charge"章节
2. 查看数据格式说明
3. 查看示例计算

**可能的修改示例**:
```c
// 如果SOC格式是: 0-25600 表示 0.00%-100.00%
uint8_t soc = (uint8_t)((soc_raw * 100) / 25600);

// 如果SOC在低字节
uint8_t soc = (uint8_t)(soc_raw & 0xFF);
```

---

### 2.4 MODE寄存器充电状态位

**文件位置**: `firmware/src/drivers/drv_fuel_gauge.c`  
**代码行数**: 第175-191行

```c
bool fuel_gauge_is_charging(void)
{
    uint16_t mode = 0;
    int ret = lp6248_read_reg16(LP6248_REG_MODE, &mode);
    
    /* Assumed: Bit 0 indicates charging status - needs verification */
    bool charging = (mode & 0x0001) != 0;
    
    LOG_DBG("MODE register: 0x%04X, charging: %d", mode, charging);
    return charging;
}
```

**需要从数据手册确认**:

1. **MODE寄存器位定义**
   - 当前假设: Bit 0 = 充电状态
   - 需要确认:
     - 哪一位表示充电状态？
     - 1表示充电还是0表示充电？
     - 是否有其他状态位（充满、错误等）？

2. **完整的MODE寄存器位图**

**验证方法**:
1. 在数据手册中查找"MODE Register"或"Status Register"章节
2. 查看位定义表（Bit Definition Table）
3. 确认充电状态位的位置和含义

**可能的修改示例**:
```c
// 如果充电状态在Bit 2，且1表示充电
bool charging = (mode & 0x0004) != 0;

// 如果充电状态在Bit 0，但0表示充电
bool charging = (mode & 0x0001) == 0;
```

---

### 2.5 CONFIG寄存器初始化值

**文件位置**: `firmware/src/drivers/drv_fuel_gauge.c`  
**代码行数**: 第99-103行

```c
bool fuel_gauge_init(void)
{
    // ...
    /* Write configuration register - ⚠️ Value needs datasheet verification */
    uint16_t config = 0x0010;  /* Assumed default config */
    ret = lp6248_write_reg16(LP6248_REG_CONFIG, config);
    // ...
}
```

**需要从数据手册确认**:

1. **CONFIG寄存器的推荐初始化值**
   - 当前假设: 0x0010
   - 需要确认:
     - 推荐的初始化值
     - 各位的功能
     - 是否需要配置特定功能

2. **CONFIG寄存器位定义**
   - 电池类型选择
   - 测量模式
   - 中断使能
   - 其他配置选项

**验证方法**:
1. 在数据手册中查找"CONFIG Register"或"Configuration"章节
2. 查看推荐配置值
3. 根据应用需求选择合适的配置

---

## 3. 数据手册获取途径

### 3.1 官方渠道

1. **芯片制造商官网**
   - 搜索"LP6248 datasheet"
   - 查找制造商官网下载页面

2. **分销商网站**
   - Digi-Key: https://www.digikey.com
   - Mouser: https://www.mouser.com
   - Arrow: https://www.arrow.com
   - 搜索"LP6248"，查看产品页面的"Documents & Media"

3. **联系供应商**
   - 联系提供LP6248芯片的硬件供应商
   - 要求提供官方数据手册

### 3.2 替代方案（如果无法获取）

如果确实无法获取LP6248数据手册，可以考虑：

1. **硬件测试验证**
   - 使用I2C扫描工具读取所有寄存器
   - 对比不同电池状态下的寄存器值
   - 反向推导寄存器功能

2. **参考类似芯片**
   - 查找LP6248的替代型号
   - 参考相同系列的其他型号数据手册

3. **联系技术支持**
   - 联系芯片制造商技术支持
   - 提供具体的寄存器问题清单

---

## 4. 对外沟通模板

可直接把下面内容发给供应商或硬件同事：

```text
我们当前在验证 23AB_02 V2 板上的 LP6248 电量计驱动，I2C 地址已确认是 0x36。
为完成固件验证，请协助提供 LP6248 官方数据手册，或至少提供以下信息：
1. VCELL / SOC / MODE(或 STATUS) / VERSION / CONFIG 的寄存器地址
2. VCELL 的位宽、字节序、LSB 分辨率与电压换算公式
3. SOC 的数据格式与百分比换算方式
4. 充电状态位所在寄存器、bit 位位置与逻辑定义
5. 推荐初始化配置值，以及上电后必须配置的寄存器项

如果完整数据手册不便提供，请提供上述页面截图或寄存器表也可以。
```

---

## 5. 验证流程

### 4.1 获得数据手册后的验证步骤

**步骤1: 寄存器地址验证**
```c
// 1. 对比数据手册中的寄存器地址表
// 2. 修改 drv_fuel_gauge.c 中的寄存器定义
// 3. 重新编译固件
```

**步骤2: 转换公式验证**
```c
// 1. 查找VCELL寄存器的LSB值
// 2. 修改 LP6248_VCELL_LSB_UV 定义
// 3. 查找SOC寄存器的格式说明
// 4. 修改 fuel_gauge_get_soc() 中的转换逻辑
```

**步骤3: 状态位验证**
```c
// 1. 查找MODE寄存器的位定义
// 2. 修改 fuel_gauge_is_charging() 中的位掩码
// 3. 确认充电状态的逻辑（1=充电 或 0=充电）
```

**步骤4: 配置值验证**
```c
// 1. 查找CONFIG寄存器的推荐值
// 2. 修改 fuel_gauge_init() 中的配置值
// 3. 根据需要配置特定功能位
```

### 4.2 硬件测试验证

**测试1: 电压读取准确性**
```bash
# 1. 使用万用表测量电池电压
# 2. 读取LP6248报告的电压
# 3. 对比误差（应小于50mV）

# 预期日志输出:
# [INF] Battery voltage: 3750 mV
# 万用表读数: 3.76V
# 误差: 10mV ✓
```

**测试2: SOC准确性**
```bash
# 1. 在已知电量状态下测试（如充满电）
# 2. 读取LP6248报告的SOC
# 3. 验证是否合理

# 预期日志输出:
# [INF] Battery SOC: 100%  (充满电时)
# [INF] Battery SOC: 50%   (半电量时)
```

**测试3: 充电状态检测**
```bash
# 1. 不连接充电器，读取充电状态
# 2. 连接充电器，读取充电状态
# 3. 验证状态变化

# 预期日志输出:
# [INF] Charging: NO   (未连接充电器)
# [INF] Charging: YES  (连接充电器)
```

**测试4: 错误处理**
```bash
# 1. 断开LP6248的I2C连接
# 2. 验证固件是否使用缓存值
# 3. 验证是否有错误日志

# 预期日志输出:
# [WRN] Failed to read SOC, returning cached value: 75%
# [WRN] Failed to read VCELL, returning cached value: 3700 mV
```

---

## 6. 修改模板

### 5.1 寄存器地址修改模板

```c
/* 修改前 */
#define LP6248_REG_VCELL         0x02  /* Voltage register (assumed) */

/* 修改后（示例：假设实际地址是0x09） */
#define LP6248_REG_VCELL         0x09  /* Voltage register - verified from datasheet */
```

### 5.2 转换公式修改模板

```c
/* 修改前 */
#define LP6248_VCELL_LSB_UV      78125  /* Assumed: 78.125 µV per LSB */

/* 修改后（示例：假设实际是1.25mV per LSB） */
#define LP6248_VCELL_LSB_UV      1250   /* 1.25 mV per LSB - verified from datasheet */
```

### 5.3 SOC格式修改模板

```c
/* 修改前 */
uint8_t soc = (uint8_t)(soc_raw >> 8);

/* 修改后（示例：假设SOC在低字节） */
uint8_t soc = (uint8_t)(soc_raw & 0xFF);

/* 或者（假设需要除以256） */
uint8_t soc = (uint8_t)((soc_raw * 100) / 256);
```

### 5.4 充电状态位修改模板

```c
/* 修改前 */
bool charging = (mode & 0x0001) != 0;  /* Bit 0 */

/* 修改后（示例：假设充电状态在Bit 2） */
bool charging = (mode & 0x0004) != 0;  /* Bit 2 */

/* 或者（假设0表示充电） */
bool charging = (mode & 0x0001) == 0;  /* Bit 0, inverted logic */
```

---

## 7. 检查清单

在获得数据手册后，请逐项检查：

- [ ] **寄存器地址**
  - [ ] VCELL寄存器地址
  - [ ] SOC寄存器地址
  - [ ] MODE寄存器地址
  - [ ] VERSION寄存器地址
  - [ ] CONFIG寄存器地址

- [ ] **数据格式**
  - [ ] VCELL的LSB值（µV或mV）
  - [ ] VCELL的字节序（大端/小端）
  - [ ] SOC的数据格式（直接百分比/带小数）
  - [ ] SOC的数据位置（高字节/低字节）

- [ ] **状态位定义**
  - [ ] MODE寄存器的充电状态位位置
  - [ ] 充电状态的逻辑（1=充电/0=充电）
  - [ ] 其他状态位（充满、错误等）

- [ ] **配置参数**
  - [ ] CONFIG寄存器的推荐初始化值
  - [ ] 需要配置的功能位
  - [ ] 电池类型选择（如果有）

- [ ] **测试验证**
  - [ ] 电压读取准确性（误差<50mV）
  - [ ] SOC读取合理性（0-100%）
  - [ ] 充电状态检测正确性
  - [ ] 错误处理机制有效性

---

## 8. 联系信息

**需要协助时联系**:
- 硬件工程师: [获取芯片供应商信息]
- 固件工程师: [修改驱动代码]
- 项目经理: [协调资源获取数据手册]

**文档更新**:
- 获得数据手册后，请更新此文档
- 记录实际的寄存器映射和转换公式
- 标记已验证的项目

---

**文档版本**: 1.0  
**创建日期**: 2026-05-12  
**状态**: ⚠️ 等待LP6248数据手册
