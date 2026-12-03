/**
 * @file lvgl.h
 * @brief LVGL 兼容转发头文件
 *
 * 说明：
 *   LVGL 官方 demos 内部使用相对路径（如 "../lvgl.h"、"../../../lvgl.h"）引用 LVGL 主头，
 *   这些相对路径默认指向 GUI_APP 目录。此处提供一个转发头文件，把对 LVGL 主头的引用
 *   统一指向真正的 lvgl/lvgl.h，从而让官方 demos 无需修改即可编译。
 */
#ifndef LVGL_FORWARD_H
#define LVGL_FORWARD_H

#include "lvgl/lvgl.h"

#endif /* LVGL_FORWARD_H */
