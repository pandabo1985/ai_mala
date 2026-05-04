# Important 问题修复计划

**修复日期**: 2026-05-03  
**优先级**: P1 - 高优先级

---

## 🟡 Important 问题清单（17个）

### 跨平台兼容性（4个）

1. **设备树编译失败** ⏳
   - 文件: drv_bmi1720.c, drv_fuel_gauge.c
   - 修复: 添加 DT_NODE_EXISTS 检查

2. **字节序问题** ⏳
   - 文件: drv_bmi1720.c, drv_fuel_gauge.c
   - 修复: 使用 sys_get_le16() API

3. **类型安全问题** ⏳
   - 文件: drv_fuel_gauge.c
   - 修复: 避免严格别名规则违反

4. **PDM启动失败无回滚** ⏳
   - 文件: drv_pdm_mic.c
   - 修复: 添加错误回滚

### 功能完整性（4个）

5. **数学函数精度未验证** ⏳
   - 文件: light_service.c
   - 修复: 使用查找表或验证精度

6. **角度积分漂移** ⏳
   - 文件: motion_service.c
   - 修复: 添加零点校准

7. **EXPORT无超时保护** ⏳
   - 文件: app_state_machine.c
   - 修复: 添加5秒超时

8. **FINISHING无超时** ⏳
   - 文件: app_state_machine.c
   - 修复: 添加3秒超时

### 可靠性（5个）

9. **I2C操作无超时** ⏳
   - 文件: drv_bmi1720.c, drv_fuel_gauge.c
   - 修复: 添加超时保护

10. **tick_counter溢出** ⏳
    - 文件: app_state_machine.c
    - 修复: 使用 k_uptime_get_32()

11. **陀螺仪数据未验证** ⏳
    - 文件: motion_service.c
    - 修复: 添加范围检查

12. **导出数据无校验** ⏳
    - 文件: export_service.c
    - 修复: 添加CRC校验

13. **无低电量保护** ⏳
    - 文件: app_state_machine.c
    - 修复: 添加电量检测

### 性能优化（4个）

14. **主循环精度不稳定** ⏳
    - 文件: main.c
    - 修复: 使用定时器替代sleep

15. **未使用深度睡眠** ⏳
    - 文件: main.c
    - 修复: 配置深度睡眠模式

16. **LED常亮功耗高** ⏳
    - 文件: light_service.c
    - 修复: 限制最大亮度

17. **IMU采样率过高** ⏳
    - 文件: drv_bmi1720.c
    - 修复: 降低采样率到50Hz

---

## 📝 修复顺序

### Phase 1: 跨平台兼容性（1-2天）
1. 设备树编译失败
2. 字节序问题
3. 类型安全问题
4. PDM启动失败无回滚

### Phase 2: 功能完整性（2-3天）
5. 数学函数精度
6. 角度积分漂移
7. EXPORT超时保护
8. FINISHING超时保护

### Phase 3: 可靠性增强（2-3天）
9. I2C超时保护
10. tick_counter溢出
11. 陀螺仪数据验证
12. 导出数据校验
13. 低电量保护

### Phase 4: 性能优化（1-2天）
14. 主循环精度
15. 深度睡眠
16. LED功耗优化
17. IMU采样率优化

---

**开始修复**: 2026-05-03  
**预计完成**: 6-10天
