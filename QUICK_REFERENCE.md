# 23AB固件开发快速参考

**项目**: ARCH BEAD 23AB固件  
**版本**: V1.0  
**日期**: 2026-05-06  

---

## 🚀 快速开始

### 编译固件
```bash
cd /Users/panda/2026_ai_pra/ai_mala
./build.sh
```

### 烧录固件
```bash
west flash
# 或
nrfjprog --program build/merged.hex --chiperase --verify --reset
```

### 查看日志
```bash
JLinkRTTViewer
# 或
screen /dev/tty.usbserial-* 115200
```

---

## 📋 已实现功能

### ✅ 核心功能
- [x] 电池电量监控（每60秒）
- [x] 低电量保护（<5%）
- [x] 充电状态检测（fake模式）
- [x] 无线充电检测（fake模式）
- [x] NFC设备信息（fake模式）
- [x] LED驱动
- [x] IMU传感器
- [x] PDM麦克风
- [x] 看门狗保护

### ⏳ 待启用功能
- [ ] 蓝牙功能（代码完成，需配置）
- [ ] 充电管理GPIO（需配置引脚）
- [ ] 无线充电I2C（需测试）
- [ ] NFC外设（需配置）

---

## 📚 文档索引

### 核心文档
1. **项目完成报告** - `docs/PROJECT_COMPLETION_REPORT.md`
2. **交付文档** - `docs/交付文档.md`
3. **交付清单** - `docs/DELIVERY_CHECKLIST.md`

### 技术文档
4. **功能审查报告** - `docs/23AB_02_功能审查报告.md`
5. **实现完成报告** - `docs/模块实现完成报告.md`
6. **项目总结** - `docs/项目总结.md`
7. **技术指导** - `docs/reference/23AB_02_电路原理图技术指导.md`

---

## 🔧 配置指南

### 启用蓝牙
1. 编辑 `firmware/prj.conf`，取消注释蓝牙配置
2. 编辑 `firmware/src/main.c`，取消注释BLE代码
3. 编辑 `firmware/CMakeLists.txt`，取消注释BLE源文件
4. 重新编译: `./build.sh`

### 配置充电管理GPIO
1. 确认硬件引脚分配
2. 编辑 `firmware/src/drivers/drv_charger.c`
3. 取消注释GPIO初始化代码
4. 更新引脚号

### 测试无线充电
1. 验证I2C22通信
2. 获取NU1680数据手册
3. 更新寄存器映射

---

## 🐛 故障排除

### 编译失败
```bash
# 清理构建
rm -rf build
./build.sh
```

### 烧录失败
```bash
# 检查J-Link连接
nrfjprog --verify
# 擦除芯片
nrfjprog --eraseall
# 重新烧录
west flash
```

### 日志无输出
```bash
# 检查RTT连接
JLinkRTTViewer
# 或使用串口
screen /dev/tty.usbserial-* 115200
```

---

## 📊 系统状态

### 内存使用
```
Flash: 40,136 / 1,462,272 字节 (2.74%)
RAM:   12,416 / 192,512 字节 (6.45%)
```

### 功耗估算
```
待机: ~65μA
活动: ~100μA
理论续航: ~13天
```

---

## 🔗 相关链接

### Nordic文档
- nRF54L15产品规格书
- nRF Connect SDK文档
- Zephyr RTOS文档

### 芯片数据手册
- NU1680无线充电接收器
- 4054锂电池充电管理
- BMI1720 6轴IMU
- LP6248电量计

---

## 📞 技术支持

**邮箱**: tech@archbead.com  
**文档**: docs@archbead.com  

---

## 📝 更新日志

### V1.0 (2026-05-06)
- ✅ 实现5个硬件模块
- ✅ 完整文档
- ✅ Git提交

---

**最后更新**: 2026-05-06  
**维护者**: ARCH BEAD技术团队
