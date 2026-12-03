#include "gpio.h"

volatile bool ac_level_high = FALSE;

void GPIO_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_AF);

    /* 先写锁存电平，再设为输出，避免方向切换瞬间误启动。 */
#if PWR8X_MCU_ONLY_TEST
    /* U5 的 12V 未上电：PA6 不输出高电平，不使用内部上拉。 */
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_2MHZ, GPIO_PIN_6);
#else
    /* 整板模式沿用高停机假设，实际 U5 型号和极性仍需确认。 */
    gpio_bit_set(GPIOA, GPIO_PIN_6);
    gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_2MHZ, GPIO_PIN_6);
#endif
    gpio_bit_reset(GPIOA, GPIO_PIN_3);    /* U5 5脚给定：零给定 */
    gpio_bit_reset(GPIOB, GPIO_PIN_9);    /* Q18/K4：线圈释放 */
	
    gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_2MHZ, GPIO_PIN_3);
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_2MHZ, GPIO_PIN_9);
    /* PA0 -> PV 分压；PA2 -> U9A 电流检测。ADC 模块不再配置 IO。 */
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_2MHZ, GPIO_PIN_0 | GPIO_PIN_2);
    /* PB7 -> Q21 集电极，板上已有上拉。 */
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_2MHZ, GPIO_PIN_7);
    /* PB10/11 -> CON11，PB14/15 -> CON12：方向、协议未定，保持输入。 */
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_2MHZ, GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_14 | GPIO_PIN_15);

    /* PB12/13 -> LED1 接口，初始电平需按实际 LED 极性确认。 */
#if LED_OUTPUT_ENABLE && !PWR8X_MCU_ONLY_TEST
    gpio_bit_write(GPIOB, GPIO_PIN_12, LED_PB12_INITIAL_HIGH ? SET : RESET);
    gpio_bit_write(GPIOB, GPIO_PIN_13, LED_PB13_INITIAL_HIGH ? SET : RESET);
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_2MHZ, GPIO_PIN_12 | GPIO_PIN_13);
#else
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_2MHZ, GPIO_PIN_12 | GPIO_PIN_13);
#endif

    /* PB3/PA15 -> J7 调试预留，PA13/14 -> SWD：不修改调试复用。 */
    ac_level_high = FALSE;
}


void GPIO_Shutdown(bool stop)
{
#if PWR8X_MCU_ONLY_TEST
    (void)stop; /* 保留 GPIO_Init 配置的 PA6 高阻态，包括异常停机路径。 */
#else
    gpio_bit_write(GPIOA, GPIO_PIN_6, stop ? SET : RESET);
#endif
}


//是否打开继电器，接入市电
void GPIO_Relay(bool on)
{
#if PWR8X_MCU_ONLY_TEST
    (void)on;
    gpio_bit_reset(GPIOB, GPIO_PIN_9);
#else
    gpio_bit_write(GPIOB, GPIO_PIN_9, on ? SET : RESET);
#endif
}


//市电输入状态读取
bool GPIO_ReadAC(void)
{
    ac_level_high = (gpio_input_bit_get(GPIOB, GPIO_PIN_7) != RESET);
    return ac_level_high;
}


//LED灯控制
bool GPIO_LED_Write(bool pb12_high, bool pb13_high)
{
#if LED_OUTPUT_ENABLE && !PWR8X_MCU_ONLY_TEST
    gpio_bit_write(GPIOB, GPIO_PIN_12, pb12_high ? SET : RESET);
    gpio_bit_write(GPIOB, GPIO_PIN_13, pb13_high ? SET : RESET);
    return TRUE;
#else
    (void)pb12_high;
    (void)pb13_high;
    return FALSE; /* 尚未在 GPIO_Init 中启用 LED 输出 */
#endif
}


//设置IO口为PWM外设输出 或者 IO口输出0
void GPIO_ReferencePWM(bool enable)
{
#if PWR8X_MCU_ONLY_TEST
    enable = FALSE; /* 即使直接调用本函数，也不把 PA3 切到定时器输出。 */
#endif
    /* 运行时模式切换：先拉低锁存，再选择普通输出或定时器输出。 */
    gpio_bit_reset(GPIOA, GPIO_PIN_3);
    gpio_init(GPIOA, enable ? GPIO_MODE_AF_PP : GPIO_MODE_OUT_PP,
              GPIO_OSPEED_2MHZ, GPIO_PIN_3);
}
