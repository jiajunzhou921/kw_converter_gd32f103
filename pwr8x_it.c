#include "pwr8x_it.h"
#include "pwr8x.h"

static void Fault_Stop(void)
{
    __disable_irq();
    /* main 初始化之前发生异常，也先建立默认引脚状态。 */
    GPIO_Init();
    PWR8X_Stop();
    while (1) {
        __NOP();
    }
}

void NMI_Handler(void)        { Fault_Stop(); }
void HardFault_Handler(void)  { Fault_Stop(); }
void MemManage_Handler(void)  { Fault_Stop(); }
void BusFault_Handler(void)   { Fault_Stop(); }
void UsageFault_Handler(void) { Fault_Stop(); }
