/**
 * @file    lv_port_indev_template.c
 * @brief   LVGL 输入接口: 触摸屏
 *
 * 触摸芯片由 BSP/TOUCH 驱动自动识别(gt9xxx / ft5206),
 * KEY0 按下时进入电阻屏校准流程。
 */
#include "lv_port_indev_template.h"
#include "../../lvgl.h"

#include "./BSP/TOUCH/touch.h"
#include "./BSP/LCD/lcd.h"
#include "./BSP/KEY/key.h"

static void touchpad_init(void);
static void touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data);
static bool touchpad_is_pressed(void);
static void touchpad_get_xy(lv_coord_t *x, lv_coord_t *y);

void lv_port_indev_init(void)
{
    static lv_indev_drv_t indev_drv;

    touchpad_init();

    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touchpad_read;
    lv_indev_drv_register(&indev_drv);
}

static void touchpad_init(void)
{
    tp_dev.init();

    /* KEY0 按下 -> 电阻屏校准 */
    if (key_scan(0) == KEY0_PRES)
    {
        lcd_clear(WHITE);
        tp_adjust();
        tp_save_adjust_data();
    }
}

static void touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;

    (void)indev_drv;

    if (touchpad_is_pressed())
    {
        touchpad_get_xy(&last_x, &last_y);
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }

    data->point.x = last_x;
    data->point.y = last_y;
}

static bool touchpad_is_pressed(void)
{
    tp_dev.scan(0);
    return (tp_dev.sta & TP_PRES_DOWN) != 0;
}

static void touchpad_get_xy(lv_coord_t *x, lv_coord_t *y)
{
    *x = tp_dev.x[0];
    *y = tp_dev.y[0];
}
