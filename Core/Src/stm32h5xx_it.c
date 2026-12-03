/**
 * @file    stm32h5xx_it.c
 * @brief   中断服务函数
 */
#include "main.h"
#include "stm32h5xx_it.h"

/* ---------------- Cortex-M33 异常 ---------------- */

void NMI_Handler(void)
{
    while (1)
    {
    }
}

void HardFault_Handler(void)
{
    while (1)
    {
    }
}

void MemManage_Handler(void)
{
    while (1)
    {
    }
}

void BusFault_Handler(void)
{
    while (1)
    {
    }
}

void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

/* HAL 时基 */
void SysTick_Handler(void)
{
    HAL_IncTick();
}
