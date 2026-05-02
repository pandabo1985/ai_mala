# nRF54L15 应用代码修复指南

## 快速修复清单

### 1. 添加缺失的头文件

#### src/services/rms_service.c
```c
#include <stddef.h>  // for NULL
#include <math.h>
```

#### src/app/app_state_machine.c
```c
#include <stddef.h>  // for NULL
```

#### src/services/light_service.c
```c
#include <math.h>  // for sinf
```

#### src/services/motion_service.c
```c
#include <math.h>  // for fabsf
```

### 2. 修复驱动路径

#### src/app/board_self_test.c
将：
```c
#include "drivers/drv_log.h"
```
改为：
```c
#include "../drivers/drv_log.h"
```

或者在 CMakeLists.txt 中添加 include 路径：
```cmake
target_include_directories(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
```

### 3. 禁用不支持的驱动

#### src/drivers/drv_pdm_mic.c
暂时禁用 DMIC 驱动，在文件开头添加：
```c
#ifndef CONFIG_AUDIO_DMIC
#warning "DMIC driver not available, using stub implementation"

// Stub implementations
int drv_pdm_mic_init(void) { return 0; }
int drv_pdm_mic_start(void) { return -ENOTSUP; }
int drv_pdm_mic_stop(void) { return 0; }
int drv_pdm_mic_read(int16_t *buffer, size_t samples) { return -ENOTSUP; }

#else
// Original implementation
#include <zephyr/drivers/audio/dmic.h>
...
#endif
```

### 4. 更新 CMakeLists.txt

在 `firmware/CMakeLists.txt` 中添加：
```cmake
# Add include directories
target_include_directories(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Add math library
target_link_libraries(app PRIVATE m)
```

## 完整修复脚本

```bash
#!/bin/bash
cd /Users/panda/2026_ai_pra/ai_mala/firmware

# 1. 修复 rms_service.c
sed -i '' '/#include <math.h>/a\
#include <stddef.h>
' src/services/rms_service.c

# 2. 修复 app_state_machine.c
sed -i '' '/#include "fake_motion_service.h"/a\
#include <stddef.h>
' src/app/app_state_machine.c

# 3. 修复 light_service.c
# (已经有 math.h)

# 4. 修复 motion_service.c
# (已经有 math.h)

# 5. 更新 CMakeLists.txt
cat >> CMakeLists.txt << 'EOF'

# Add include directories
target_include_directories(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Link math library
target_link_libraries(app PRIVATE m)
EOF

echo "✅ 修复完成！"
```

## 验证编译

```bash
cd /opt/nordic/ncs/nrf
rm -rf build
export ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb
export GNUARMEMB_TOOLCHAIN_PATH=/usr/local
west build -b cb23_nrf54l15/nrf54l15/cpuapp applications/cb23_firmware \
  --pristine --no-sysbuild -- -DBOARD_ROOT=/Users/panda/2026_ai_pra/ai_mala/firmware
```

## 预期结果

修复后应该能够成功编译，生成：
- `build/zephyr/zephyr.elf` - ELF 可执行文件
- `build/zephyr/zephyr.hex` - HEX 烧录文件
- `build/zephyr/zephyr.bin` - BIN 烧录文件

## 注意事项

1. **DMIC 驱动**: nRF54L15 的 DMIC 驱动可能与 nRF52840 不同，需要查阅 SDK 文档
2. **LED Strip**: WS2812 驱动需要验证是否支持 nRF54L15
3. **数学库**: 确保链接了 `libm` 以支持 `sinf`, `fabsf` 等函数
