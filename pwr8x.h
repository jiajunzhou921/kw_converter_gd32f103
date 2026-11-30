#ifndef PWR8X_H
#define PWR8X_H

/* 统一包含各模块头文件，main 只需包含本文件。 */
#include "gpio.h"
#include "adc.h"
#include "pwm.h"
#include "systick.h"

void PWR8X_Stop(void); /* 测试模式保留 PA6 高阻、PA3/PB9 低；不保证硬件断能 */

#endif
