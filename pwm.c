#include "pwm.h"
#include "gpio.h"

static uint32_t pwm_period = 0U;
static uint32_t pwm_frequency = 0U;
static bool pwm_initialized = FALSE;

void PWM_Init(void)
{
    /* GPIO_Init 已把 PA3 配为低电平输出，此处只初始化定时器。 */
    GPIO_Shutdown(TRUE);
    rcu_periph_clock_enable(RCU_TIMER1);
    timer_deinit(TIMER1);
    pwm_period = 0U;
    pwm_frequency = 0U;
    pwm_initialized = TRUE;
}

bool PWM_Start(uint32_t frequency_hz)
{
#if PWR8X_MCU_ONLY_TEST
    (void)frequency_hz;
    PWM_Stop();
    return FALSE; /* U5 未上电，禁止 PA3 向它输出 PWM。 */
#else
    timer_parameter_struct timer;  //保存定时器的分频、周期、计数方向
    timer_oc_parameter_struct channel;  //保存输出通道是否启用、输出极性
    uint32_t timer_hz;
    uint32_t divider;  //确定一个PWM周期需要多少个时钟周期
    uint32_t prescaler;
    uint32_t period;   //计数器最大值

    GPIO_Shutdown(TRUE);
    PWM_Stop();
    if (!pwm_initialized || (frequency_hz == 0U)) {
        return FALSE;
    }
    timer_hz = rcu_clock_freq_get(CK_APB1);  //取总线频率，若总线分频，ft = 2*fapb
    if ((RCU_CFG0 & RCU_CFG0_APB1PSC) != RCU_APB1_CKAHB_DIV1) {
        timer_hz *= 2U;
    }
    divider = timer_hz / frequency_hz;
    if (divider < 2U) {
        return FALSE;
    }
    /* 16 位计数器，比较值可取 period 以表示精确的 100%。 */
    prescaler = (divider + 65534U) / 65535U;
    if ((prescaler == 0U) || (prescaler > 65536U)) {
        return FALSE;
    }
    period = divider / prescaler;
    if ((period < 2U) || (period > 65535U)) {
        return FALSE;
    }
    /* PA3=TIMER1_CH3 默认映射，不改动 SWD/JTAG。 */
    if ((AFIO_PCF0 & AFIO_PCF0_TIMER1_REMAP) != 0U) {
        return FALSE;
    }
		
    timer_deinit(TIMER1);  //复位 TIMER1 的配置
    timer_struct_para_init(&timer);  //填入官方库的默认参数
		
    timer.prescaler = (uint16_t)(prescaler - 1U);
    timer.period = period - 1U;
    timer.alignedmode = TIMER_COUNTER_EDGE;
    timer.counterdirection = TIMER_COUNTER_UP;
    timer.clockdivision = TIMER_CKDIV_DIV1;
    timer_init(TIMER1, &timer);
		
    timer_channel_output_struct_para_init(&channel);
    channel.outputstate = TIMER_CCX_ENABLE;
    channel.ocpolarity = TIMER_OC_POLARITY_HIGH;
    timer_channel_output_config(TIMER1, TIMER_CH_3, &channel);
		
    timer_channel_output_mode_config(TIMER1, TIMER_CH_3, TIMER_OC_MODE_PWM0);
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_3, 0U);   //设置比较值为0，占空比初始化默认为0%
		
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_3, TIMER_OC_SHADOW_ENABLE);
    timer_auto_reload_shadow_enable(TIMER1);
    timer_event_software_generate(TIMER1, TIMER_EVENT_SRC_UPG);
		
    GPIO_ReferencePWM(TRUE);
    timer_enable(TIMER1);
    pwm_period = period;
    pwm_frequency = timer_hz / (prescaler * period);
    return TRUE;
#endif
}

// 50% 占空比 PWM_SetDuty(500)
bool PWM_SetDuty(uint16_t permille)
{
    if ((pwm_period == 0U) || (permille > 1000U)) {
        return FALSE;
    }
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_3, (uint16_t)((pwm_period * permille + 500U) / 1000U));
    return TRUE;
}

uint32_t PWM_GetFrequency(void)
{
    return pwm_frequency;
}

void PWM_Stop(void)
{
    /* PA3 先脱离定时器并拉低，再关定时器。 */
    GPIO_ReferencePWM(FALSE);
    if (pwm_initialized) {
        timer_disable(TIMER1);
    }
    pwm_period = 0U;
    pwm_frequency = 0U;
}
