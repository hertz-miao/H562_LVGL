/**
 * @file    lv_port_disp_template.c
 * @brief   LVGL 显示接口: FMC 16位 8080 LCD + GPDMA 刷屏
 *
 * 双缓冲(各 40 行) + GPDMA1_Channel0(内存 -> FMC 数据口):
 *   - CPU 只负责设置窗口并启动 DMA, 传输完成后在中断里通知 LVGL;
 *   - LVGL 在 DMA 搬运一块时渲染另一块, 渲染与刷屏并行。
 */
#include "lv_port_disp_template.h"
#include "../../lvgl.h"

#include "./BSP/LCD/lcd.h"

#define MY_DISP_HOR_RES     (800)       /* 屏幕宽度 */
#define DISP_BUF_LINES      (40)        /* 每块缓冲区的行数 */

static lv_disp_drv_t *g_disp_drv = NULL;    /* 供 DMA 完成回调使用 */

static void disp_init(void);
static void disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p);
static void disp_dma_cplt_cb(void);
static void lcd_draw_fast_rgb_color(int16_t sx, int16_t sy, int16_t ex, int16_t ey, uint16_t *color);

/**
 * @brief       CPU 刷屏(仅当单次数据超过 DMA 长度上限时使用)
 */
static void lcd_draw_fast_rgb_color(int16_t sx, int16_t sy, int16_t ex, int16_t ey, uint16_t *color)
{
    uint16_t w = ex - sx + 1;
    uint16_t h = ey - sy + 1;
    uint32_t draw_size = (uint32_t)w * h;
    volatile uint16_t *lcd_ram = &LCD->LCD_RAM;

    lcd_set_window(sx, sy, w, h);
    lcd_write_ram_prepare();

    while (draw_size--)
    {
        *lcd_ram = *color++;
    }
}

void lv_port_disp_init(void)
{
    disp_init();

    /* 双缓冲: DMA 搬一块时 LVGL 渲染另一块 */
    static lv_disp_draw_buf_t draw_buf;
    static lv_color_t buf_1[MY_DISP_HOR_RES * DISP_BUF_LINES];
    static lv_color_t buf_2[MY_DISP_HOR_RES * DISP_BUF_LINES];
    lv_disp_draw_buf_init(&draw_buf, buf_1, buf_2, MY_DISP_HOR_RES * DISP_BUF_LINES);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = lcddev.width;
    disp_drv.ver_res = lcddev.height;
    disp_drv.flush_cb = disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    g_disp_drv = &disp_drv;
    lcd_dma_set_cplt_callback(disp_dma_cplt_cb);
}

static void disp_init(void)
{
    lcd_init();
    lcd_display_dir(1);     /* 横屏 */
}

static void disp_dma_cplt_cb(void)
{
    if (g_disp_drv != NULL)
    {
        lv_disp_flush_ready(g_disp_drv);
    }
}

static void disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    uint32_t w = (uint32_t)(area->x2 - area->x1 + 1);
    uint32_t h = (uint32_t)(area->y2 - area->y1 + 1);
    uint32_t bytes = w * h * 2;                 /* 16bit: 像素数 * 2 */

    if (bytes <= 0xFFFFU)                       /* GPDMA 单次最多 65535 字节 */
    {
        lcd_set_window(area->x1, area->y1, (uint16_t)w, (uint16_t)h);
        lcd_write_ram_prepare();
        lcd_dma_send((uint16_t *)color_p, bytes);
    }
    else
    {
        lcd_draw_fast_rgb_color(area->x1, area->y1, area->x2, area->y2, (uint16_t *)color_p);
        lv_disp_flush_ready(disp_drv);
    }
}
