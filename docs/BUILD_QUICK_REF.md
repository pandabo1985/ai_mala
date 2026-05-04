# nRF54L15 编译快速参考

## 一键构建

```bash
./build.sh              # 增量构建
./build.sh --pristine   # 完全重新构建
./build.sh --clean      # 清理后构建
```

## 手动构建

```bash
# 设置环境
export ZEPHYR_BASE=/opt/nordic/ncs/zephyr
export BOARD_ROOT=$(pwd)/firmware
export ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb
export GNUARMEMB_TOOLCHAIN_PATH=/usr/local

# 构建
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware

# 清理构建
west build -t clean

# 完全重新构建
rm -rf build && west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware
```

## 常用命令

```bash
# 查看板子列表
west boards | grep nrf54

# 查看构建配置
west build -t menuconfig

# 查看固件大小
arm-none-eabi-size build/firmware/zephyr/zephyr.elf

# 查看内存映射
arm-none-eabi-nm -S --size-sort build/firmware/zephyr/zephyr.elf

# 反汇编
arm-none-eabi-objdump -d build/firmware/zephyr/zephyr.elf > firmware.asm
```

## 环境变量速查

| 变量 | 值 | 说明 |
|------|-----|------|
| `ZEPHYR_BASE` | `/opt/nordic/ncs/zephyr` | Zephyr 核心路径 |
| `BOARD_ROOT` | `$(pwd)/firmware` | 自定义板子路径 |
| `ZEPHYR_TOOLCHAIN_VARIANT` | `gnuarmemb` | 工具链类型 |
| `GNUARMEMB_TOOLCHAIN_PATH` | `/usr/local` | GCC 工具链路径 |

## 板子标识符

```
cb23_nrf54l15/nrf54l15/cpuapp
     ↓            ↓        ↓
   板子名       SoC名   CPU变体
```

## 配置文件位置

```
firmware/
├── prj.conf                                    # 项目配置
├── boards/arm/cb23_nrf54l15/
│   ├── board.yml                               # 板子元数据
│   ├── cb23_nrf54l15_nrf54l15_cpuapp.dts      # 设备树
│   └── cb23_nrf54l15_nrf54l15_cpuapp_defconfig # 板子默认配置
└── CMakeLists.txt                              # 构建配置
```

## 输出文件

```
build/firmware/zephyr/
├── zephyr.elf          # ELF 可执行文件（带调试信息）
├── zephyr.hex          # Intel HEX 格式（烧录用）
├── zephyr.bin          # 二进制格式
├── zephyr.map          # 链接映射文件
└── zephyr.dts          # 编译后的设备树
```

## 故障排查

### 问题：找不到板子
```bash
# 检查 BOARD_ROOT 是否设置
echo $BOARD_ROOT

# 检查板子文件是否存在
ls firmware/boards/arm/cb23_nrf54l15/board.yml
```

### 问题：找不到工具链
```bash
# 检查 GCC 是否安装
which arm-none-eabi-gcc

# 检查版本
arm-none-eabi-gcc --version
```

### 问题：编译错误
```bash
# 查看详细错误
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware -v

# 清理后重试
rm -rf build
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware
```

## 性能数据

当前固件大小（v1.0）：
- **Flash**: 36.8 KB (text + data)
- **RAM**: 11.8 KB (bss)
- **总计**: 48.6 KB

## 工具链信息

- **编译器**: GNU ARM Embedded GCC 15.2.0
- **链接器**: GNU ld (BFD) 2.46.0
- **目标架构**: ARM Cortex-M33
- **ABI**: AAPCS (ARM Architecture Procedure Call Standard)
- **浮点**: Soft-float (软件浮点)

## 编译选项

```
-mcpu=cortex-m33        # 目标 CPU
-mthumb                 # Thumb 指令集
-mabi=aapcs             # ARM ABI
-mfp16-format=ieee      # IEEE 半精度浮点
-Os                     # 优化大小
-ffunction-sections     # 函数独立段
-fdata-sections         # 数据独立段
-Wl,--gc-sections       # 链接时垃圾回收
```

## 关键 Kconfig 选项

```kconfig
# 必需配置
CONFIG_LOG=y                    # 日志系统
CONFIG_REBOOT=y                 # 重启支持
CONFIG_I2C=y                    # I2C 总线
CONFIG_PWM=y                    # PWM

# 可选优化
CONFIG_SIZE_OPTIMIZATIONS=y     # 大小优化
CONFIG_LOG_MODE_MINIMAL=y       # 最小日志
CONFIG_MINIMAL_LIBC=y           # 最小 C 库
```

## 调试技巧

```bash
# 1. 启用详细构建输出
west build -b cb23_nrf54l15/nrf54l15/cpuapp firmware -- -v

# 2. 查看预处理后的设备树
cat build/firmware/zephyr/zephyr.dts

# 3. 查看最终配置
cat build/firmware/zephyr/.config

# 4. 查看符号表
arm-none-eabi-nm build/firmware/zephyr/zephyr.elf | less

# 5. 查看段信息
arm-none-eabi-objdump -h build/firmware/zephyr/zephyr.elf
```

## 相关文档

- 📖 [完整构建指南](BUILD_GUIDE.md)
- 📖 [固件架构文档](../FIRMWARE_ARCHITECTURE.md)
- 📖 [项目索引](../PROJECT_INDEX.md)
