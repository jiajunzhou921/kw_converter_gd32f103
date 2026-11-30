#include "systick.h"

volatile uint32_t tick_ms = 0U;

bool SysTick_Init(void)
{
    /* 官方启动文件已调用 SystemInit，main 不再重复调用。 */
    SystemCoreClock = rcu_clock_freq_get(CK_AHB);
    if ((SystemCoreClock < 1000U) || ((SystemCoreClock % 1000U) != 0U)) {
        return FALSE;
    }
    tick_ms = 0U;
    return SysTick_Config(SystemCoreClock / 1000U) == 0U;
}

void SysTick_Handler(void)
{
    ++tick_ms;
}

uint32_t SysTick_GetTick(void)
{
    return tick_ms;
}

void Delay_ms(uint32_t ms)
{
    const uint32_t start = tick_ms;
    while ((uint32_t)(tick_ms - start) < ms) {
        __NOP();
    }
}
