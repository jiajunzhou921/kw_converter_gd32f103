#ifndef PWR8X_ADC_H
#define PWR8X_ADC_H

#include "gd32f10x.h"

#define ADC_PV_CHANNEL       ADC_CHANNEL_0
#define ADC_CURRENT_CHANNEL  ADC_CHANNEL_2
#define ADC_VREF_MV          3300U /* 标称值，标定后修改 */
#define ADC_TIMEOUT_MS       2U

/* 定义在 adc.c；Keil Watch 可直接观察这些变量。 */
extern volatile uint16_t pv_adc;
extern volatile uint16_t current_adc;
extern volatile uint32_t pv_mv;
extern volatile uint32_t current_ma;
extern volatile bool adc_ok;
extern volatile bool adc_saturated;

void ADC_Init(void); /* 先 GPIO_Init、SysTick_Init，再调用本函数 */
bool ADC_Read(uint8_t channel, uint16_t *value); /* 主循环使用，带超时 */
bool ADC_Update(void); /* 两路都成功再更新结果；失败保留上次数据 */
uint32_t ADC_PV_mV(uint16_t raw);
uint32_t ADC_Current_mA(uint16_t raw);

#endif
