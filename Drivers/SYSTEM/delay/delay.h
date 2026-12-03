/**
 * @file    delay.h
 * @brief   使用SysTick的普通计数模式对延迟进行管理(支持OS)
 *           提供delay_init初始化函数， delay_us和delay_ms等延时函数
 */

#ifndef __DELAY_H
#define __DELAY_H

#include "./SYSTEM/sys/sys.h"


void delay_init(uint16_t sysclk);   /* 初始化延迟函数 */
void delay_ms(uint16_t nms);        /* 延时nms */
void delay_us(uint32_t nus);        /* 延时nus */

#endif

