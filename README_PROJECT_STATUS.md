# 23AB固件开发项目 - 当前状态

**项目**: ARCH BEAD 23AB固件  
**板型**: 23AB_02 / nRF54L15  
**状态**: 可编译，可开始真机 bring-up，仍有硬件验证缺口  
**最近核对日期**: 2026-05-18

---

## 当前结论

仓库已经具备一条稳定的 nRF54L15 构建路径，也有可用的真机 bring-up 文档基础，但仍不能按“硬件能力全部闭环”描述。当前更准确的状态是：

- 板级引脚映射、RTT 日志路径、主工程构建链已验证
- BLE、NFC、IMU、PDM 已有上板路径，待真机逐项确认
- LP6248、4054、NU1680 相关能力仍存在板级或数据手册层面的验证缺口

---

## 已验证项

### 构建与静态检查

以下命令已在 2026-05-18 重新验证：

```bash
./build.sh --pristine
python3 firmware/tests/static/test_23ab_pinmap.py
python3 firmware/tests/static/test_23ab_docs_consistency.py
```

### 当前构建结果

```
Flash: 166040 B / 1428 KB (11.35%)
RAM:   37432 B / 188 KB (19.44%)
状态:  构建成功
```

说明：

- 这是当前重新构建得到的实测数据
- 早期状态文档中的旧资源占用数字已全部作废，应以本页数据为准

---

## 模块状态

| 模块 | 当前状态 | 说明 |
|------|----------|------|
| 蓝牙功能 | ✅ 默认启用，待真机联调 | `prj.conf` 与 `CMakeLists.txt` 已接入 BLE |
| NFC功能 | ✅ 代码已接入，待贴靠验证 | 使用 nRF54L15 内置 NFCT |
| IMU传感器 | ✅ 初始化路径已接入，待真机验证 | 关注 BMI1720 chip ID 与轮询数据 |
| PDM麦克风 | ✅ 初始化路径已接入，待真机验证 | 当前自检只验证 `mic_init()` |
| 电量传感器 | ⚠️ 已接入主循环，待数据手册确认 | LP6248 寄存器映射和换算公式未最终确认 |
| 充电管理 | ⚠️ 驱动存在，板级不可观测 | 4054 状态脚未接 MCU |
| 无线充电 | ⚠️ 接口保留，板级不可观测 | `i2c22` 在当前 DTS 中 disabled |
| LED驱动 | ✅ 已接入 | 单总线数字 LED，P1.12 |

---

## 当前调试入口

### 编译

```bash
./build.sh
./build.sh --pristine
```

### 烧录

```bash
west flash -d build/firmware
```

### 查看日志

```bash
JLinkRTTViewer
```

### 真机调试文档

- `docs/hardware/23AB_02_BRINGUP_DEBUG_GUIDE.html`
- `firmware/tests/hil/README.md`

---

## 当前风险

### 1. 电量数据可信度

LP6248 驱动已接到主循环，但寄存器定义、SOC 格式、电压换算和 charging 位解释仍需官方数据手册校准。

### 2. 充电与无线充电状态不可直接观测

- 4054 状态脚未接入 MCU
- NU1680 状态总线在当前评审版板级定义中未连接 MCU

因此日志里的 charger / wireless 状态不能直接当作产品级硬件结论。

### 3. 自动化验证链不完整

- `firmware/tests/hil/` 目前只提供手工真机流程基线
- `native_sim` 单测在当前 macOS 环境下受 Zephyr POSIX 限制，建议在 Linux 或 CI 中运行

---

## 下一步建议

### 近期

1. 按 `docs/hardware/23AB_02_BRINGUP_DEBUG_GUIDE.html` 做首轮真机 bring-up
2. 记录 BLE 广播、NFC 贴靠、BMI1720 chip ID、PDM 初始化结果
3. 在 Linux 环境补跑 `native_sim` 单测

### 后续

4. 获取 LP6248 官方数据手册并校准驱动
5. 决定是否在下一版硬件中引出 4054 / NU1680 状态观测路径
6. 将手工 HIL 清单逐步升级为可回归的测试资产

---

**当前判断**: 工程已进入“可上板调试”阶段，但仍未达到“硬件功能全部闭环”的状态。
