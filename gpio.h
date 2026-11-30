#ifndef PWR8X_GPIO_H
#define PWR8X_GPIO_H

#include "gd32f10x.h"

/* 1：仅下载器给 3.3V 供电。U5/U9 未上电，禁止功率控制输出。
 * 0：整板模式；必须先确认供电、U5 型号和停机极性，不能直接带功率上电。
 */
#define PWR8X_MCU_ONLY_TEST      1

/* LED 极性未确认，默认输入；确认初始电平后改为 1，重新编译。 */
#define LED_OUTPUT_ENABLE       0
#define LED_PB12_INITIAL_HIGH   0
#define LED_PB13_INITIAL_HIGH   0

extern volatile bool ac_level_high; /* 定义在 gpio.c */

void GPIO_Init(void);
void GPIO_Shutdown(bool stop); /* 测试模式不驱动 PA6；整板模式按高停机实现，待实板确认 */
void GPIO_Relay(bool on);      /* 测试模式强制 PB9 低；整板模式 TRUE 通电 */
bool GPIO_ReadAC(void);        /* PB7 原始电平，不等于交流是否存在 */
bool GPIO_LED_Write(bool pb12_high, bool pb13_high); /* 电平，不是亮灭 */

/* PWM 模块运行时切换 PA3 模式；所有 gpio_init 都放在 gpio.c。
 * 上电初始模式仍统一由 GPIO_Init 配置。
 */
void GPIO_ReferencePWM(bool enable);

#endif
