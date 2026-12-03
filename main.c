#include "pwr8x.h"

int main(void)
{
    /* 所有模块统一在主循环之前初始化。 */
    GPIO_Init();                 /* 所有 IO：模拟输入、数字输入、默认输出 */
    if (!SysTick_Init()) {       /* 1 ms 时基：延时及 ADC 超时 */
        PWR8X_Stop();
        while (1) { }
    }
    PWM_Init();                  /* TIMER1 默认停止，PA3 保持低电平 */
    ADC_Init();                  /* ADC0：PA0 电压、PA2 电流 */
    PWR8X_MPPT_Init();            /* MPPT 状态复位；默认禁止功率启动 */

    /* 当前 gpio.h 中 PWR8X_MCU_ONLY_TEST=1：仅下载器供电测试。
     * PA6 高阻，PA3/PB9 低，PWM/继电器启动被锁住，SWD 保留。
     * Watch 先看 tick_ms 和 adc_ok，验证 MCU 时基和 ADC 转换。
     * U9 没有 12V 供电，current_ma 不能作为实际电流读数。
     */
    while (1) {
        if (!ADC_Update()) {     /* 更新 adc.c 中的两路采样变量 */
            PWR8X_Stop();
            while (1) { }       /* 超时后保持停机，复位后重新初始化 */
        }
        PWR8X_MPPT_Update();     /* 用本次 ADC 数据检查限值、定时扰动占空比 */
        GPIO_ReadAC();          /* 更新 gpio.c 中 PB7 原始电平 */
        Delay_ms(1U);
    }
}
