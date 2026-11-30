#ifndef PWR8X_SYSTICK_H
#define PWR8X_SYSTICK_H

#include "gd32f10x.h"

extern volatile uint32_t tick_ms; /* 在 systick.c 定义，供 Keil Watch 观察运行时间 */

bool SysTick_Init(void);
uint32_t SysTick_GetTick(void);
void Delay_ms(uint32_t ms); /* 时基成功且中断开启后，仅在主循环调用 */

#endif
