#ifndef PWR8X_PWM_H
#define PWR8X_PWM_H

#include "gd32f10x.h"

void PWM_Init(void); /* TIMER1 默认关闭，PA3 为普通低电平输出 */
bool PWM_Start(uint32_t frequency_hz); /* MCU 测试模式拒绝启动并返回 FALSE */
bool PWM_SetDuty(uint16_t permille);   /* 0~1000 千分比，作用于 U5 给定 */
uint32_t PWM_GetFrequency(void);       /* 实际整数频率，停止时为 0 */
void PWM_Stop(void);                  /* 停止定时器，PA3 切回低电平输出 */

#endif
