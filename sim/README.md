# LVGL PC 预览器

在 Windows 上直接预览 `ui/` 里的界面，不用烧板子。

- **复用**：`Middlewares/LVGL/GUI/lvgl`（LVGL 8.2 + 工程自己的 `lv_conf.h`）、`ui/`（EEZ 导出 + 手写逻辑）
- **只替换**：显示 → Win32 GDI 窗口；触摸 → 鼠标
- **零第三方依赖**：不需要 SDL2 / Qt / vcpkg，只用系统自带的 gdi32、user32
- **与固件构建完全隔离**：根 `CMakeLists.txt` 只收集 `ui/`、`src/`、`lvgl/src`、`demos`，不含 `sim/`

## 构建

```powershell
cmake -S sim -B sim/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build sim/build
```

产物：`sim/build/lvgl_sim.exe`（MinGW GCC 13.2 已验证，0 warning）

## 运行

```powershell
# 窗口模式：鼠标点击 = 触摸，ESC 退出，F12 截图到 sim_shot.bmp
sim\build\lvgl_sim.exe

# 启动直接进桌面（跳过开机动画和登录）
sim\build\lvgl_sim.exe --screen desktop

# 无窗口：渲染 N 帧后存 BMP，可用于批量出图 / CI
sim\build\lvgl_sim.exe --shot out.bmp --frames 60
sim\build\lvgl_sim.exe --shot desktop.bmp --frames 60 --screen desktop
```

`--screen` 可选 `boot`（默认）/ `login` / `desktop`。

## 改完界面怎么预览

```powershell
cmake --build sim/build        # 只重编改动的文件, 约 1~2 秒
sim\build\lvgl_sim.exe
```

> 新增 `ui/` 下的**.c 文件**时需要重新 `cmake -S sim -B sim/build`（GLOB 不感知新文件），
> 只改已有文件则直接 `--build` 即可。

## 已知差异

| 项 | 板子 | 模拟器 |
|---|---|---|
| 颜色格式 | RGB565 | 同（flush 后再转 32bit 给 GDI） |
| 刷新方式 | GPDMA + 双缓冲 40 行 | 整屏单缓冲，直接内存拷贝 |
| 时间基准 | TIM6 1ms → `lv_tick_inc(1)` | `GetTickCount()` 差值 |
| 输入 | GT9xxx / FT5206 触摸 | 鼠标左键 |
| FPS 监视器 | 真实帧率 | 受 Windows 定时器影响，仅供参考 |

布局、字体、颜色、动画、控件行为**完全一致**，因为跑的是同一份 LVGL 和同一份 `ui/` 代码。

## 文件说明

| 文件 | 作用 |
|---|---|
| `sim_main.c` | LVGL 初始化、Win32 窗口、flush/indev 驱动、BMP 截图 |
| `CMakeLists.txt` | 独立工程，GLOB 收集 LVGL 内核 + `ui/`，排除 `ui_port.c` |
| `build/` | 构建输出（已被 `.gitignore` 忽略） |
