/**
 * @file ui_port.c
 * @brief 用户界面接入层实现
 *
 * 自动探测生成 UI 的 "ui.h":
 *   存在  -> ui_init() 初始化界面; 主循环 ui_tick()
 *   不存在 -> 回退到 LVGL 官方示例 lv_demo_widgets()
 *
 * 说明：
 *   - EEZ Studio(LVGL v8 目标) 会生成 ui_init() 和 ui_tick()，
 *     其中 ui_tick() 内部已经调用了 lv_timer_handler()。
 *   - 若你用的是只生成 ui_init() 的工具(如 SquareLine)，
 *     把 ui_port_tick() 里的 ui_tick() 改成 lv_timer_handler() 即可。
 */

#include "ui_port.h"
#include "lvgl.h"
#include "lv_demo_widgets.h"        /* 未导入 UI 时的官方默认示例 */

/*--------------------------------------------------------------------
 * 探测是否已导入生成的 UI 代码
 *------------------------------------------------------------------*/
#if defined(__has_include)
#  if __has_include("ui.h")
#    include "ui.h"
#    define UI_PORT_HAS_UI      1
#  else
#    define UI_PORT_HAS_UI      0
#  endif
#else
#  define UI_PORT_HAS_UI        0
#endif

void ui_port_init(void)
{
#if UI_PORT_HAS_UI
    ui_init();                      /* 运行生成器导出的界面 */
#else
    lv_demo_widgets();              /* 尚未导入 UI: 跑官方默认示例 */
#endif
}

void ui_port_tick(void)
{
#if UI_PORT_HAS_UI
    ui_tick();                      /* EEZ 生成: 刷新界面(不含 LVGL 事务处理) */
#endif
    lv_timer_handler();             /* LVGL 事务处理(定时器/刷新/输入), 必须周期调用 */
}
