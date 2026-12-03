# LVGL 8.2 仿 Windows 10 桌面（纯整活）

在 正点原子STM32H562VIT6开发板上跑起来的 LVGL 8.2 图形界面：开机动画 → 锁屏登录 → Win10 风格桌面，
带任务栏、开始菜单、可用的计算器和系统属性页。同时提供一个 **PC 端预览器**，改 UI 不用重新烧录。
工程基于CubeMX + GCC构建

![桌面](docs/screenshots/desktop.png)

| 开机动画 | 锁屏登录 |
|---|---|
| ![boot](docs/screenshots/boot.png) | ![login](docs/screenshots/login.png) |

## 功能

- **开机动画**：Windows logo + 逐点转圈，4 秒后进入锁屏
- **锁屏登录**：时钟/日期实时刷新，点击头像或 Sign in 登录
- **桌面**：Win10 壁纸、桌面图标、任务栏、开始菜单
- **计算器**：完整的 Windows 标准计算器状态机（链式求值，不做运算优先级）
- **系统属性**：显示本机真实硬件信息（STM32H562VIT6 @0.25GHz / 640 KB SRAM / 2 MB Flash / Cortex-M33）
- **FPS 监视器**：右上角实时帧率与 CPU 占用
- **未激活水印**：右下角任务栏上方，中文文字用微软雅黑烘焙成透明图片

## 硬件

| 项目 | 型号 |
|---|---|
| MCU | STM32H562VIT6，Cortex-M33，250 MHz，2 MB Flash / 640 KB SRAM |
| 屏幕 | 800×480 TFT，FMC 16 位 8080 并口（NE1 / A22） |
| 触摸 | GT9xxx / FT5206 自动识别，软件 I2C |
| 校准数据 | AT24CXX EEPROM |

## 软件栈

| 组件 | 版本 / 说明 |
|---|---|
| LVGL | 8.2.0，RGB565，192 KB 内存池 |
| UI 设计 | EEZ Studio 导出（LVGL 8.4 风格，靠 `ui/eez_compat.h` 兼容 8.2） |
| 构建 | CMake ≥ 3.22 + Ninja + arm-none-eabi-gcc |
| HAL | STM32Cube HAL（CubeMX 生成的 CMake 工程） |

## 目录结构

```
Core/                    CubeMX 生成: 启动、时钟、中断、HAL 配置
Drivers/SYSTEM/          时钟 / 延时 / 串口(printf 重定向)
Drivers/BSP/             LCD / TOUCH / LED / KEY / TIMER / IIC / 24CXX
Middlewares/LVGL/        LVGL 源码 + 移植层 + 官方 demos
ui/                      界面代码: EEZ 导出 + 手写逻辑
  screens.c              三屏 UI 构建 (boot / login / desktop)
  win10_actions.c        事件动作、时钟、窗口管理、水印
  calc_core.c            计算器状态机 (可在 PC 上单元测试)
  ui_port.c/h            界面接入层
  eez_compat.h           EEZ 代码的版本兼容补丁
sim/                     PC 端预览器 (Win32 GDI, 零第三方依赖)
tools/                   水印图片生成脚本
```

## 快速开始

### 1. 编译固件

```bash
cmake --preset Debug
cmake --build build/Debug
```

产物：`build/Debug/H562_LVGL.elf`

> Release 用 `cmake --preset Release`。Debug 已开 `-O2 -g3`（CubeMX 默认的 `-O0` 会让 LVGL 慢到几乎不可用）。

### 2. PC 端预览（不用烧板子）

```bash
cmake -S sim -B sim/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build sim/build
sim/build/lvgl_sim.exe                  # 鼠标左键 = 触摸，ESC 退出，F12 截图
sim/build/lvgl_sim.exe --screen desktop # 直接进桌面
```

预览器复用同一份 `ui/` 和同一份 LVGL 源码，只把显示层换成 Win32 GDI 窗口、输入层换成鼠标，
所以**布局、字体、颜色、动画与实机一致**。详见 [`sim/README.md`](sim/README.md)。

### 3. 触摸校准

上电时按住 KEY0（PA1）进入校准流程，校准结果存进 EEPROM。

## 性能优化

| 措施 | 效果 |
|---|---|
| `-O2` 编译 | 最大头，`-O0` 下 LVGL 完全跑不动 |
| FMC 写时序 ADDSET 0x11 → 0x02 | 缩短总线等待（DATAST 保持 17 拍 ≥ 50 ns 脉宽） |
| GPDMA1_Channel0 内存→FMC 刷屏 | 把 CPU 从逐像素写总线中解放出来 |
| 双缓冲（每块 40 行） | 渲染与刷屏并行，DMA 完成中断里 `lv_disp_flush_ready()` |
| 内联 `volatile uint16_t*` 写像素 | 去掉逐像素函数调用开销 |
| 指令缓存 + 刷新周期 16 ms | 空闲时 CPU 占用明显下降 |

## 说明

- 与本仓库无关的第三方组件版权归各自作者所有：LVGL (MIT)、STM32 HAL / CMSIS (BSD-3-Clause / Apache-2.0)、EEZ Studio 生成的代码。
- `Drivers/BSP` 与 `Drivers/SYSTEM` 的驱动框架参考自正点原子 STM32H5 开发板例程，已适配本工程的 CMake 结构与硬件时序。
- 界面中的 "Windows"、"MSNMSL" 等文字仅用于演示仿制效果，本项目与 Microsoft 无任何关联。
