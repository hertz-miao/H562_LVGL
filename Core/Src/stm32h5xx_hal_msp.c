/**
 * @file    stm32h5xx_hal_msp.c
 * @brief   HAL 全局 MSP 初始化
 *
 * 各外设的 MSP 初始化分别放在对应驱动中:
 *   LCD/FMC -> lcd.c, 串口 -> usart.c, 定时器 -> btim.c
 */
#include "main.h"

void HAL_MspInit(void)
{
    /* 全局 MSP 初始化: 目前无需配置 */
}
