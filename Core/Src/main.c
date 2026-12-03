/**
 * @file    main.c
 * @brief   STM32H562VIT6 + LVGL 8.2 仿 Windows 10 桌面
 *
 * 启动流程:
 *   HAL_Init -> 250MHz 时钟 -> 板级驱动 -> LVGL 移植层 -> 界面
 * 主循环:
 *   ui_port_tick() 内部调用 lv_timer_handler()
 */
#include "main.h"

#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"
#include "./SYSTEM/usart/usart.h"
//#include "./BSP/LED/led.h"
//#include "./BSP/KEY/key.h"
#include "./BSP/TIMER/btim.h"

#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"
#include "ui_port.h"

int main(void)
{
    HAL_Init();
    HAL_ICACHE_Enable();                            /* 使能指令缓存 */
    sys_stm32_clock_init(250, 4, 2, 2);             /* 250MHz: HSE 8MHz, PLLN/M/P/Q = 250/4/2/2 */

    delay_init(250);                                /* 延时函数 */
    usart_init(115200);                             /* 串口1, printf 输出 */
    //led_init();
    //key_init();
    btim_timx_int_init(10 - 1, 25000 - 1);          /* TIM6 1ms 中断, 为 LVGL 提供时基 */

    lv_init();
    lv_port_disp_init();                            /* 显示: LCD 初始化 + 双缓冲 + GPDMA 刷屏 */
    lv_port_indev_init();                           /* 输入: 触摸屏 */

    ui_port_init();                                 /* 有 ui.h 时运行 EEZ 界面, 否则跑官方示例 */

    while (1)
    {
        ui_port_tick();                             /* 界面心跳(内部调用 lv_timer_handler) */
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}
