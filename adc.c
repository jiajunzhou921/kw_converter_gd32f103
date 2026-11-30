#include "adc.h"
#include "systick.h"
#include <stddef.h>

volatile uint16_t vb_adc = 0U;
volatile uint16_t current_adc = 0U;
volatile uint32_t vb_mv = 0U;
volatile uint32_t current_ma = 0U;
volatile bool adc_ok = FALSE;
volatile bool adc_saturated = FALSE;
static bool adc_ready = FALSE;

void ADC_Init(void)
{
    adc_ready = FALSE;
    adc_ok = FALSE;
    adc_saturated = FALSE;
    vb_adc = 0U;
    current_adc = 0U;
    vb_mv = 0U;
    current_ma = 0U;

    rcu_periph_clock_enable(RCU_ADC0);
    /* APB2=108 MHz 时，ADC 时钟为 108/16=6.75 MHz。 */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV16);
    adc_deinit(ADC0);
    adc_mode_config(ADC_MODE_FREE);
    adc_special_function_config(ADC0, ADC_SCAN_MODE, DISABLE);
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, DISABLE);
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 1U);
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL,
                                       ADC0_1_2_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);
    adc_enable(ADC0);
    Delay_ms(2U);
    /* 官方库说明 GD32F10X_MD 没有该校准功能，不调用校准等待函数。 */
    adc_ready = TRUE;
}

bool ADC_Read(uint8_t channel, uint16_t *value)
{
    uint32_t start;
    if (!adc_ready || (value == NULL) ||
        ((channel != ADC_VB_CHANNEL) && (channel != ADC_CURRENT_CHANNEL))) {
        return FALSE;
    }
    adc_regular_channel_config(ADC0, 0U, channel, ADC_SAMPLETIME_239POINT5);
    adc_flag_clear(ADC0, ADC_FLAG_EOC);
    start = SysTick_GetTick();
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
    while (adc_flag_get(ADC0, ADC_FLAG_EOC) == RESET) {
        if ((uint32_t)(SysTick_GetTick() - start) >= ADC_TIMEOUT_MS) {
            adc_disable(ADC0);
            adc_ready = FALSE;
            adc_ok = FALSE;
            return FALSE;
        }
    }
    *value = adc_regular_data_read(ADC0);
    return TRUE;
}

bool ADC_Update(void)
{
    uint16_t vb;
    uint16_t current;
    adc_ok = FALSE;
    if (!ADC_Read(ADC_VB_CHANNEL, &vb) ||
        !ADC_Read(ADC_CURRENT_CHANNEL, &current)) {
        return FALSE;
    }
    vb_adc = vb;
    current_adc = current;
    vb_mv = ADC_VB_mV(vb);
    current_ma = ADC_Current_mA(current);
    adc_saturated = (vb == 4095U) || (current == 4095U);
    adc_ok = TRUE;
    return TRUE;
}

uint32_t ADC_VB_mV(uint16_t raw)
{
    /* VB 分压：(82k + 12k + 4.7k) / 4.7k = 21。 */
    return (uint32_t)((uint64_t)raw * ADC_VREF_MV * 21U / 4095U);
}

uint32_t ADC_Current_mA(uint16_t raw)
{
    /* 三只 5mOhm 并联，放大 13*3.2 倍：I[mA]=V_PA2[mV]*375/26。
     * 原理图标称换算，尚未零点/增益标定，是采样回流路径电流。
     */
    return (uint32_t)((uint64_t)raw * ADC_VREF_MV * 375U /
                      (4095U * 26U));
}
