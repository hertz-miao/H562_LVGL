/**
 * @file    btim.h
 * @brief   基本定时器 驱动代码
 */

#ifndef __BTIM_H
#define __BTIM_H

#include "./SYSTEM/sys/sys.h"


/******************************************************************************************************/
/* 基本定时器 定义 */

#define BTIM_TIMX_INT                    TIM6
#define BTIM_TIMX_INT_IRQn               TIM6_IRQn
#define BTIM_TIMX_INT_IRQHandler         TIM6_IRQHandler
#define BTIM_TIMX_INT_CLK_ENABLE()       do{ __HAL_RCC_TIM6_CLK_ENABLE(); }while(0)  /* TIM6 时钟使能 */

/******************************************************************************************************/

void btim_timx_int_init(uint16_t arr, uint16_t psc);

#endif

















