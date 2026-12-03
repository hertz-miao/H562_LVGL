# ui —— 用户界面接入目录（EEZ Studio / SquareLine Studio）

本目录 = **设计工具导出的 UI 代码** + **接入层（`ui_port.c/h`，属于本工程，勿删）**。

## 两条链路

```
main.c
  └─ ui_port_init()   → 有 ui/ui.h 就跑 ui_init(); 否则跑 lv_demo_widgets()
  └─ ui_port_tick()   → 有 ui/ui.h 就跑 ui_tick(); 否则跑 lv_timer_handler()
```

`ui_port.c` 用 `__has_include("ui.h")` 自动判断，**你不需要改 main.c**。

## EEZ Studio 导出怎么放

1. EEZ Studio 新建工程：**LVGL 版本选 v8**（本工程是 v8.2），分辨率 **800×480**，色深 **16bit**。
2. `Export → Export UI Files`，导出目录选到本工程的 **`ui/`**（或 `src/`，CMake 两者都会收集）。
3. 导出后目录大致是：
   ```
   ui/
   ├── ui.c / ui.h            ← 含 ui_init() / ui_tick()
   ├── screens.c / .h
   ├── styles.c / .h
   ├── fonts.c / .h
   ├── images.c / .h
   ├── vars.c / .h
   ├── actions.c / .h
   └── eez-flow.cpp / .h      ← 只有用了 Flow 才有(C++，已支持)
   ```
4. 重新跑一次 CMake（GLOB 不感知新文件，**必须**）：
   ```
   cmake --preset Debug
   cmake --build build/Debug
   ```

## 注意事项

| 项 | 说明 |
|---|---|
| Flow（流程图） | 会用 C++（`eez-flow.cpp`）。工程已 `enable_language(CXX)`，能直接编译 |
| 中文字体 | EEZ 里给文本控件选带中文的字体（导入 ttf 并选字符集），否则显示方块 |
| 图片 | EEZ 生成的 `ui_img_*.c` 直接用；若用 PNG 解码器需在 `lv_conf.h` 开 `LV_USE_PNG` |
| 自定义逻辑 | 在 EEZ 里用 **User Action / Call Function**，实现在你自己单独的文件里，避免被下次导出覆盖 |
| 重新导出后 | 只要文件名不变，直接覆盖即可；**新增了文件要再跑一次 cmake** |

## 想换回官方示例
把 `ui/ui.h` 临时改名（例如 `ui.h.bak`）并重新 `cmake --preset Debug`，就会自动回退到 `lv_demo_widgets()`。

---

## 当前已接入：仿 Windows 10 界面（EEZ `win10-lvgl-eez`）

来源：`D:\HuaweiMoveData\Users\32416\Documents\deepseek-harness\default-workspace\win10-lvgl-eez`
（`src/ui` + `user/`），已拷入本目录。

### 流程
**开机动画 → 登录锁屏 → 桌面**（任务栏 / 开始菜单 / 计算器 / 此电脑）。

### 本工程做的适配

| 项 | 说明 |
|---|---|
| 分辨率 | 原工程 800×400 → 本屏 **800×480**：屏幕/背景拉满；任务栏下移到 y=440；开始菜单下移到 y=224；锁屏头像区下移 80px；开机画面下移 40px |
| LVGL 版本 | 原工程 8.4 → 本工程 8.2；`LV_SCR_LOAD_ANIM_FADE_IN` 在 `eez_compat.h` 里映射为 `FADE_ON` |
| 字体 | 开启 Montserrat 10/12/14/16/18/20/30/48 |
| 浮点 printf | 计算器使用 `%f/%e`，链接加 `-u _printf_float`（nano.specs 默认不支持） |
| 内存池 | `LV_MEM_SIZE` 100KB → **192KB**（Win10 UI 对象与样式较多） |
| 硬件信息 | 处理器改为 **STM32H562VIT6 @0.25GHz**、内存 **640 KB SRAM**、存储 **2 MB Flash**、系统类型 **ARM Cortex-M33 32-bit**、设备名 **H562-LVGL** |
| 计算器 | `calc_core.c`（纯 C 状态机）+ `win10_actions.c`；PC 端 36 项单元测试全部通过 |
| 未激活水印 | 桌面**右下角、任务栏上方**；文字用 Windows 系统字体**微软雅黑**在 PC 端烘焙成 208×57 的 RGB565+Alpha 小图（`ui/ui_win_watermark.c`，约 36KB Flash），**不搬整套中文字库**；生成脚本 `tools/gen_win_watermark.ps1` |
| 帧率 | 右上角（`LV_USE_PERF_MONITOR_POS = LV_ALIGN_TOP_RIGHT`，显示 FPS + CPU%） |

### 业务代码
- `win10_actions.c/h`：15 个 action（开机 / 登录 / 开始菜单 / 窗口 / 时钟 / 计算器）
- `calc_core.c/h`：计算器状态机（链式求值，与 Windows 标准计算器行为一致）
- 注意：**不要**把 `test_calc.c` 拷进来（它带 `main()`，会和嵌入式主程序冲突）
