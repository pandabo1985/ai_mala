# nRF54L15 固件编译技术教程

## 目录
1. [环境概述](#环境概述)
2. [编译系统架构](#编译系统架构)
3. [关键技术点](#关键技术点)
4. [常见问题与解决方案](#常见问题与解决方案)
5. [优化建议](#优化建议)

---

## 环境概述

### 硬件平台
- **MCU**: Nordic nRF54L15 (ARM Cortex-M33)
- **自定义板子**: cb23_nrf54l15
- **架构**: ARM Cortex-M33 with TrustZone

### 软件工具链
- **RTOS**: Zephyr RTOS 3.7.99
- **SDK**: Nordic nRF Connect SDK (位于 `/opt/nordic/ncs/`)
- **构建工具**: West (v1.5.0)
- **编译器**: GNU ARM Embedded GCC 15.2.0
- **构建系统**: CMake 3.31.4 + Ninja

---

## 编译系统架构

### 1. West 工作空间结构

```
/opt/nordic/ncs/          # West workspace 根目录
├── .west/                # West 元数据
│   └── config            # West 配置文件
├── zephyr/               # Zephyr RTOS 核心
├── nrf/                  # Nordic 专有模块
├── nrfxlib/              # Nordic 库
├── modules/              # 第三方模块
│   └── hal/nordic/nrfx/  # Nordic HAL
└── toolchains/           # 工具链（可选）
```

### 2. 项目目录结构

```
ai_mala/
├── firmware/             # 固件源码
│   ├── boards/           # 自定义板子定义
│   │   └── arm/
│   │       └── cb23_nrf54l15/
│   │           ├── board.yml              # 板子元数据
│   │           ├── cb23_nrf54l15_*.dts    # 设备树
│   │           ├── cb23_nrf54l15_*_defconfig
│   │           └── Kconfig.*
│   ├── src/              # 应用源码
│   ├── CMakeLists.txt    # 顶层 CMake
│   ├── prj.conf          # 项目配置
│   └── Kconfig
└── build/                # 构建输出目录
    └── firmware/
        └── zephyr/
            ├── zephyr.elf
            ├── zephyr.hex
            └── zephyr.bin
```

---

## 关键技术点

### 1. 环境变量配置

#### ZEPHYR_BASE
指向 Zephyr RTOS 核心目录：
```bash
export ZEPHYR_BASE=/opt/nordic/ncs/zephyr
```

**作用**：
- CMake 通过此变量定位 Zephyr 核心文件
- 包含路径、模块加载、工具链查找都依赖此变量

#### BOARD_ROOT
指向自定义板子定义目录：
```bash
export BOARD_ROOT=/Users/panda/2026_ai_pra/ai_mala/firmware
```

**作用**：
- 让 Zephyr 能够找到项目自定义的板子定义
- 支持多个 BOARD_ROOT，用分号分隔

#### ZEPHYR_TOOLCHAIN_VARIANT
指定工具链类型：
```bash
export ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb
```

**可选值**：
- `zephyr`: Zephyr SDK（官方推荐）
- `gnuarmemb`: GNU ARM Embedded
- `xtools`: Crosstool-NG
- `llvm`: LLVM/Clang

#### GNUARMEMB_TOOLCHAIN_PATH
GNU ARM Embedded 工具链路径：
```bash
export GNUARMEMB_TOOLCHAIN_PATH=/usr/local
```

**说明**：
- 工具链二进制文件应在 `$GNUARMEMB_TOOLCHAIN_PATH/bin/` 下
- 例如：`/usr/local/bin/arm-none-eabi-gcc`

### 2. 板子标识符格式

#### 新版 Zephyr 格式（推荐）
```bash
west build -b <board>/<soc>/<variant>
```

**示例**：
```bash
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware
```

**解析**：
- `cb23_nrf54l15`: 板子名称（来自 board.yml 的 `board.name`）
- `nrf54l15`: SoC 名称（来自 board.yml 的 `socs[].name`）
- `cpuapp`: CPU 变体（来自 board.yml 的 `variants[].name`）

#### board.yml 结构
```yaml
board:
  name: cb23_nrf54l15
  vendor: lowpower
  socs:
  - name: nrf54l15
    variants:
    - name: cpuapp
      cpucluster: cpuapp
```

### 3. 设备树（Device Tree）

#### 设备树文件命名规则
```
<board>_<soc>_<variant>.dts
```

**示例**：
```
cb23_nrf54l15_nrf54l15_cpuapp.dts
```

#### 设备树编译流程
```
.dts (源文件)
  ↓ (C 预处理器)
.dts.pre (预处理后)
  ↓ (dtc 编译器)
.dtb (二进制)
  ↓ (生成器)
devicetree_generated.h (C 头文件)
```

#### 常见设备树宏
```c
// 获取设备
#define DEVICE_DT_GET(node_id)

// 获取总线
#define DT_BUS(node_id)

// 通过标签获取节点
#define DT_NODELABEL(label)

// 检查节点是否存在
#define DT_NODE_EXISTS(node_id)
```

### 4. Kconfig 配置系统

#### 配置优先级（从低到高）
```
1. Kconfig 默认值
2. <board>_defconfig (板子默认配置)
3. prj.conf (项目配置)
4. .config.sysbuild (sysbuild 配置)
5. 命令行 -D 参数
```

#### 关键配置选项

**日志系统**：
```kconfig
CONFIG_LOG=y                    # 启用日志
CONFIG_LOG_DEFAULT_LEVEL=3      # 默认级别（INF）
CONFIG_LOG_MODE_MINIMAL=y       # 最小日志模式（节省内存）
```

**C 库选择**：
```kconfig
CONFIG_MINIMAL_LIBC=y           # 最小 C 库（默认）
CONFIG_PICOLIBC=y               # Picolibc（支持浮点数学）
CONFIG_NEWLIB_LIBC=y            # Newlib（功能完整）
```

**系统功能**：
```kconfig
CONFIG_REBOOT=y                 # 系统重启支持
CONFIG_WATCHDOG=y               # 看门狗
CONFIG_PRINTK=y                 # printk 支持
```

**驱动**：
```kconfig
CONFIG_I2C=y                    # I2C 总线
CONFIG_PWM=y                    # PWM
CONFIG_SPI=y                    # SPI
CONFIG_GPIO=y                   # GPIO
```

### 5. CMake 构建系统

#### 顶层 CMakeLists.txt 结构
```cmake
cmake_minimum_required(VERSION 3.20.0)

# 查找 Zephyr 包（必须在 project() 之前）
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

# 定义项目
project(firmware)

# 添加源文件
target_sources(app PRIVATE
    src/main.c
    src/drivers/drv_bmi1720.c
    # ...
)

# 添加包含目录
target_include_directories(app PRIVATE
    src
)
```

#### Zephyr 特殊目标
- `app`: 应用程序库
- `zephyr`: Zephyr 核心库
- `kernel`: 内核库
- `drivers__*`: 驱动库

---

## 常见问题与解决方案

### 问题 1: "west: unknown command 'build'"

**原因**：不在 West workspace 中运行

**解决方案**：
```bash
# 方法 1: 设置 ZEPHYR_BASE
export ZEPHYR_BASE=/opt/nordic/ncs/zephyr

# 方法 2: 在 West workspace 根目录运行
cd /opt/nordic/ncs
west build -b <board> <app_path>
```

### 问题 2: "No board named 'xxx' found"

**原因**：自定义板子未被识别

**解决方案**：
```bash
# 设置 BOARD_ROOT
export BOARD_ROOT=/path/to/your/firmware

# 检查板子是否被识别
west boards | grep cb23
```

### 问题 3: "Unable to find 'arm-zephyr-eabi'"

**原因**：Zephyr SDK 未安装或不完整

**解决方案**：
```bash
# 方法 1: 使用 GNU ARM Embedded
export ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb
export GNUARMEMB_TOOLCHAIN_PATH=/usr/local

# 方法 2: 安装 Zephyr SDK
wget https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.16.8/zephyr-sdk-0.16.8_macos-aarch64.tar.xz
tar xf zephyr-sdk-0.16.8_macos-aarch64.tar.xz
cd zephyr-sdk-0.16.8
./setup.sh
```

### 问题 4: "undefined reference to 'xxx'"

**原因**：缺少必要的 Kconfig 配置或头文件

**解决方案**：
```bash
# 1. 检查是否包含正确的头文件
#include <zephyr/sys/reboot.h>  # sys_reboot
#include <zephyr/logging/log.h>  # LOG_*

# 2. 启用相应的 Kconfig
CONFIG_REBOOT=y
CONFIG_LOG=y
```

### 问题 5: "implicit declaration of function"

**原因**：缺少头文件或宏定义

**解决方案**：
```c
// 日志系统
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(module_name, LOG_LEVEL_INF);

// 然后才能使用
LOG_INF("message");
LOG_ERR("error");
```

---

## 优化建议

### 1. 编译速度优化

#### 使用 ccache
```bash
# 安装 ccache
brew install ccache

# Zephyr 会自动检测并使用 ccache
```

#### 并行编译
```bash
# Ninja 默认使用所有 CPU 核心
# 可以手动限制
west build -- -j4
```

### 2. 固件大小优化

#### 编译器优化级别
```kconfig
CONFIG_SIZE_OPTIMIZATIONS=y     # -Os 优化大小
CONFIG_SPEED_OPTIMIZATIONS=y    # -O2 优化速度
CONFIG_DEBUG_OPTIMIZATIONS=y    # -Og 调试优化
```

#### 移除未使用代码
```kconfig
CONFIG_LINKER_ORPHAN_SECTION_PLACE=y  # 放置孤立段
CONFIG_LINKER_ORPHAN_SECTION_WARN=y   # 警告孤立段
```

#### 禁用不需要的功能
```kconfig
# 禁用 Shell
# CONFIG_SHELL is not set

# 禁用 Console
# CONFIG_CONSOLE is not set

# 使用最小日志
CONFIG_LOG_MODE_MINIMAL=y
```

### 3. RAM 优化

#### 减少栈大小
```kconfig
CONFIG_MAIN_STACK_SIZE=1024
CONFIG_IDLE_STACK_SIZE=256
CONFIG_ISR_STACK_SIZE=512
```

#### 使用静态内存分配
```kconfig
# 禁用动态内存
# CONFIG_HEAP_MEM_POOL_SIZE is not set
```

### 4. 调试优化

#### 启用详细日志
```kconfig
CONFIG_LOG=y
CONFIG_LOG_DEFAULT_LEVEL=4      # DBG 级别
CONFIG_LOG_PRINTK=y
CONFIG_LOG_BACKEND_UART=y
```

#### 启用断言
```kconfig
CONFIG_ASSERT=y
CONFIG_ASSERT_LEVEL=2
```

#### 生成调试信息
```bash
# CMake 配置
west build -- -DCMAKE_BUILD_TYPE=Debug
```

---

## 完整构建脚本示例

```bash
#!/bin/bash
# build.sh - 完整的构建脚本

set -e  # 遇到错误立即退出

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}=== nRF54L15 固件构建 ===${NC}"

# 1. 设置环境变量
echo -e "${YELLOW}[1/4] 设置环境变量...${NC}"
export ZEPHYR_BASE=/opt/nordic/ncs/zephyr
export BOARD_ROOT=$(pwd)/firmware
export ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb
export GNUARMEMB_TOOLCHAIN_PATH=/usr/local

# 2. 检查工具链
echo -e "${YELLOW}[2/4] 检查工具链...${NC}"
if ! command -v arm-none-eabi-gcc &> /dev/null; then
    echo -e "${RED}错误: 未找到 arm-none-eabi-gcc${NC}"
    exit 1
fi
echo "工具链版本: $(arm-none-eabi-gcc --version | head -n1)"

# 3. 清理旧构建（可选）
if [ "$1" == "--clean" ]; then
    echo -e "${YELLOW}[3/4] 清理旧构建...${NC}"
    rm -rf build
fi

# 4. 构建固件
echo -e "${YELLOW}[4/4] 构建固件...${NC}"
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware "$@"

# 5. 显示结果
if [ $? -eq 0 ]; then
    echo -e "${GREEN}✓ 构建成功！${NC}"
    echo ""
    echo "固件文件："
    ls -lh build/firmware/zephyr/zephyr.{elf,hex,bin} 2>/dev/null
    echo ""
    echo "固件大小："
    arm-none-eabi-size build/firmware/zephyr/zephyr.elf
else
    echo -e "${RED}✗ 构建失败${NC}"
    exit 1
fi
```

---

## 参考资料

- [Zephyr 官方文档](https://docs.zephyrproject.org/)
- [Nordic nRF Connect SDK 文档](https://developer.nordicsemi.com/nRF_Connect_SDK/doc/latest/)
- [West 工具文档](https://docs.zephyrproject.org/latest/develop/west/index.html)
- [Device Tree 规范](https://www.devicetree.org/)
- [Kconfig 语言](https://www.kernel.org/doc/html/latest/kbuild/kconfig-language.html)
