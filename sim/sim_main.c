/**
 * @file    sim_main.c
 * @brief   LVGL 8.2 PC 端预览器 (Win32 GDI, 零第三方依赖)
 *
 * 直接复用工程里的 ui/ 与 Middlewares/LVGL/GUI/lvgl，只把最底层的
 * "显示 + 触摸" 换成 Windows 窗口和鼠标，因此预览效果与板子一致。
 *
 * 用法:
 *   lvgl_sim.exe                                    窗口模式(鼠标点击)
 *   lvgl_sim.exe --screen desktop                   启动直接进桌面
 *   lvgl_sim.exe --shot out.bmp --frames 60         无窗口渲染后存 BMP
 *
 * 快捷键: ESC 退出, F12 截图到 sim_shot.bmp
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "lvgl.h"
#include "ui.h"
#include "screens.h"

#define SIM_HOR_RES     800
#define SIM_VER_RES     480

/* ---------------- 帧缓冲 ---------------- */
static lv_color_t        s_draw_buf_mem[SIM_HOR_RES * SIM_VER_RES];   /* LVGL 渲染缓冲(整屏) */
static lv_disp_draw_buf_t s_draw_buf;
static uint16_t          s_fb[SIM_HOR_RES * SIM_VER_RES];             /* RGB565 画面 */
static uint8_t           s_dib[SIM_HOR_RES * SIM_VER_RES * 4];        /* BGRA, 给 GDI 用 */
static BITMAPINFO        s_bmi;

static volatile int      s_dirty = 1;                                  /* 画面是否有更新 */

/* ---------------- 输入 ---------------- */
static int16_t s_mouse_x = SIM_HOR_RES / 2;
static int16_t s_mouse_y = SIM_VER_RES / 2;
static int     s_mouse_down = 0;

/* ---------------- 窗口 ---------------- */
static HWND    s_hwnd = NULL;
static int     s_shot_request = 0;

/* ================================================================== */
/*  LVGL 驱动层                                                        */
/* ================================================================== */

static void disp_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    int32_t w = lv_area_get_width(area);
    int32_t h = lv_area_get_height(area);

    for (int32_t y = 0; y < h; y++)
    {
        memcpy(&s_fb[(size_t)(area->y1 + y) * SIM_HOR_RES + area->x1],
               color_p + (size_t)y * w,
               (size_t)w * sizeof(lv_color_t));
    }

    s_dirty = 1;
    lv_disp_flush_ready(drv);
}

static void indev_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
    data->point.x = s_mouse_x;
    data->point.y = s_mouse_y;
    data->state   = s_mouse_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void sim_lvgl_init(void)
{
    lv_init();

    lv_disp_draw_buf_init(&s_draw_buf, s_draw_buf_mem, NULL, SIM_HOR_RES * SIM_VER_RES);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res  = SIM_HOR_RES;
    disp_drv.ver_res  = SIM_VER_RES;
    disp_drv.flush_cb = disp_flush_cb;
    disp_drv.draw_buf = &s_draw_buf;
    lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type    = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = indev_read_cb;
    lv_indev_drv_register(&indev_drv);

    memset(&s_bmi, 0, sizeof(s_bmi));
    s_bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    s_bmi.bmiHeader.biWidth       = SIM_HOR_RES;
    s_bmi.bmiHeader.biHeight      = -SIM_VER_RES;      /* 负数 = 自上而下 */
    s_bmi.bmiHeader.biPlanes      = 1;
    s_bmi.bmiHeader.biBitCount    = 32;
    s_bmi.bmiHeader.biCompression = BI_RGB;
}

/* ================================================================== */
/*  画面输出                                                          */
/* ================================================================== */

static void fb_to_dib(void)
{
    const int n = SIM_HOR_RES * SIM_VER_RES;

    for (int i = 0; i < n; i++)
    {
        uint16_t c = s_fb[i];
        uint8_t  r = (uint8_t)((c >> 11) & 0x1F);
        uint8_t  g = (uint8_t)((c >> 5) & 0x3F);
        uint8_t  b = (uint8_t)(c & 0x1F);

        r = (uint8_t)((r << 3) | (r >> 2));
        g = (uint8_t)((g << 2) | (g >> 4));
        b = (uint8_t)((b << 3) | (b >> 2));

        s_dib[i * 4 + 0] = b;
        s_dib[i * 4 + 1] = g;
        s_dib[i * 4 + 2] = r;
        s_dib[i * 4 + 3] = 255;
    }
}

static void present(void)
{
    if (!s_dirty || !s_hwnd) return;

    fb_to_dib();
    s_dirty = 0;

    HDC hdc = GetDC(s_hwnd);
    SetStretchBltMode(hdc, COLORONCOLOR);
    StretchDIBits(hdc, 0, 0, SIM_HOR_RES, SIM_VER_RES, 0, 0, SIM_HOR_RES, SIM_VER_RES,
                  s_dib, &s_bmi, DIB_RGB_COLORS, SRCCOPY);
    ReleaseDC(s_hwnd, hdc);
}

/* 24 位 BMP(自下而上存储), 任意看图软件都能打开 */
static int save_bmp(const char *path)
{
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    const DWORD row_bytes = ((SIM_HOR_RES * 3 + 3) / 4) * 4;
    const DWORD img_bytes = row_bytes * SIM_VER_RES;

    fb_to_dib();

    memset(&ih, 0, sizeof(ih));
    ih.biSize        = sizeof(ih);
    ih.biWidth       = SIM_HOR_RES;
    ih.biHeight      = SIM_VER_RES;
    ih.biPlanes      = 1;
    ih.biBitCount    = 24;
    ih.biCompression = BI_RGB;
    ih.biSizeImage   = img_bytes;

    memset(&fh, 0, sizeof(fh));
    fh.bfType    = 0x4D42;                     /* "BM" */
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize    = fh.bfOffBits + img_bytes;

    FILE *fp = fopen(path, "wb");
    if (!fp) { printf("无法写入 %s\n", path); return -1; }

    fwrite(&fh, sizeof(fh), 1, fp);
    fwrite(&ih, sizeof(ih), 1, fp);

    uint8_t *row = (uint8_t *)malloc(row_bytes);
    if (!row) { fclose(fp); return -1; }

    for (int y = SIM_VER_RES - 1; y >= 0; y--)     /* BMP 自下而上 */
    {
        memset(row, 0, row_bytes);
        for (int x = 0; x < SIM_HOR_RES; x++)
        {
            const uint8_t *p = &s_dib[((size_t)y * SIM_HOR_RES + x) * 4];
            row[x * 3 + 0] = p[0];
            row[x * 3 + 1] = p[1];
            row[x * 3 + 2] = p[2];
        }
        fwrite(row, row_bytes, 1, fp);
    }

    free(row);
    fclose(fp);
    printf("已保存截图: %s\n", path);
    return 0;
}

/* ================================================================== */
/*  窗口与消息循环                                                     */
/* ================================================================== */

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_MOUSEMOVE:
        s_mouse_x = (int16_t)LOWORD(lp);
        s_mouse_y = (int16_t)HIWORD(lp);
        return 0;

    case WM_LBUTTONDOWN:
        s_mouse_x = (int16_t)LOWORD(lp);
        s_mouse_y = (int16_t)HIWORD(lp);
        s_mouse_down = 1;
        SetCapture(hwnd);
        return 0;

    case WM_LBUTTONUP:
        s_mouse_down = 0;
        ReleaseCapture();
        return 0;

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) { DestroyWindow(hwnd); }
        else if (wp == VK_F12) { s_shot_request = 1; }
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wp, lp);
}

static int create_window(void)
{
    WNDCLASSA wc;
    RECT rc = { 0, 0, SIM_HOR_RES, SIM_VER_RES };

    memset(&wc, 0, sizeof(wc));
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = wnd_proc;
    wc.hInstance     = GetModuleHandleA(NULL);
    wc.hCursor       = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.lpszClassName = "LVGL_SIM";
    RegisterClassA(&wc);

    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

    s_hwnd = CreateWindowA("LVGL_SIM", "H562 LVGL Simulator (800x480)",
                           WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT,
                           rc.right - rc.left, rc.bottom - rc.top,
                           NULL, NULL, wc.hInstance, NULL);
    if (!s_hwnd) { printf("创建窗口失败\n"); return -1; }

    ShowWindow(s_hwnd, SW_SHOW);
    UpdateWindow(s_hwnd);
    return 0;
}

/* ================================================================== */

static enum ScreensEnum screen_id_from_name(const char *name)
{
    if (!strcmp(name, "login"))   return SCREEN_ID_LOGIN;
    if (!strcmp(name, "desktop")) return SCREEN_ID_DESKTOP;
    return SCREEN_ID_BOOT;
}

int main(int argc, char **argv)
{
    const char *shot   = NULL;
    const char *screen = NULL;
    int frames = 30;

    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "--shot") && i + 1 < argc)        shot   = argv[++i];
        else if (!strcmp(argv[i], "--screen") && i + 1 < argc) screen = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else printf("忽略参数: %s\n", argv[i]);
    }

    if (!shot && create_window() != 0) return 1;

    sim_lvgl_init();

    ui_init();
    if (screen) loadScreen(screen_id_from_name(screen));

    /* ---- 无窗口截图模式 ---- */
    if (shot)
    {
        for (int i = 0; i < frames; i++)
        {
            lv_tick_inc(16);
            ui_tick();
            lv_timer_handler();
        }
        int rc = save_bmp(shot);
        return rc == 0 ? 0 : 1;
    }

    /* ---- 交互模式 ---- */
    printf("窗口已打开: 鼠标点击 = 触摸, F12 截图, ESC 退出\n");

    DWORD last = GetTickCount();
    int quit = 0;

    while (!quit)
    {
        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) { quit = 1; break; }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (quit) break;

        DWORD now = GetTickCount();
        if (now != last)
        {
            lv_tick_inc((uint32_t)(now - last));
            last = now;
        }

        ui_tick();
        lv_timer_handler();
        present();

        if (s_shot_request)
        {
            s_shot_request = 0;
            save_bmp("sim_shot.bmp");
        }

        Sleep(4);
    }

    return 0;
}
