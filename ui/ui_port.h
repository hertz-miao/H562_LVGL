/**
 * @file ui_port.h
 * @brief 用户界面接入层(UI Port)
 *
 * 作用：把"生成器导出的 UI 代码"和"主程序"解耦。
 *      main.c 只调用下面的两个函数，不关心用的是哪个设计工具、
 *      也不关心导出后的具体函数名。
 *
 * 当前支持：
 *   - EEZ Studio  (LVGL v8 目标) : 生成 ui_init() / ui_tick()
 *   - SquareLine Studio          : 生成 ui_init()
 *   - 未导入任何 UI              : 自动回退到 LVGL 官方示例 lv_demo_widgets()
 *
 * 探测方式：只要工程里存在 "ui.h"(生成器都会生成这个头文件)，
 *          就自动使用导出的 UI。
 */

#ifndef UI_PORT_H
#define UI_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化用户界面
 * @note  必须在 lv_init() 以及 lv_port_disp_init()/lv_port_indev_init() 之后调用
 */
void ui_port_init(void);

/**
 * @brief 界面心跳
 * @note  在主循环里周期调用(会自动处理 LVGL 事务)
 */
void ui_port_tick(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_PORT_H */
