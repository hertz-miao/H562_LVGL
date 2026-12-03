/**
 * @file eez_compat.h
 * @brief EEZ Studio 生成代码的兼容补丁（不会被 EEZ 导出覆盖）
 *
 * 作用：
 *   1. EEZ 生成的 screens.c 里用 _("...") 包装文本（翻译支持），但导出包中没有
 *      定义 _() 宏，这里在 _ 未定义时提供直通实现。
 *   2. EEZ 目前按 LVGL 8.3+ 生成代码，而本工程是 LVGL 8.2，个别 API 名字不同，
 *      这里做版本适配。
 *
 * 通过 CMake 以 "-include" 的方式强制包含到 ui/ 下的源文件里。
 */

#ifndef EEZ_COMPAT_H
#define EEZ_COMPAT_H

#include "lvgl.h"

#ifndef _
#define _(s)    (s)
#endif

#if (LVGL_VERSION_MAJOR == 8) && (LVGL_VERSION_MINOR <= 2)
/* LVGL 8.3 起 LV_SCR_LOAD_ANIM_FADE_ON 改名为 LV_SCR_LOAD_ANIM_FADE_IN */
#define LV_SCR_LOAD_ANIM_FADE_IN    LV_SCR_LOAD_ANIM_FADE_ON
#endif

#endif /* EEZ_COMPAT_H */
