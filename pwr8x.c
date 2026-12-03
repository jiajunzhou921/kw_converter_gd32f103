#include "pwr8x.h"

volatile mppt_state_t mppt_state = MPPT_DISABLED; 
volatile mppt_fault_t mppt_fault = MPPT_FAULT_NONE;
volatile uint16_t mppt_duty = 0U;       		// 当前已下发的 PA3 占空比，千分比
volatile uint32_t mppt_power_mw = 0U;  			// 输入功率，mW

static uint32_t mppt_changed_ms = 0U;  			// 最近一次改变占空比的时刻
static uint32_t mppt_sample_ms = 0U;   			// 最近一次接收样本的时刻
static uint64_t mppt_power_sum = 0U;   			// 本窗口各次 V[mV]*I[mA] 的累计值，uW
static uint32_t mppt_sample_count = 0U; 		// 本窗口已累计的有效样本组数
static uint32_t mppt_previous_power = 0U; 	// 用于比较功率变化的基准
static bool mppt_have_previous = FALSE; 		// 是否已建立第一轮功率比较基准
static int32_t mppt_direction = 1;   				// +1 增大 PA3 占空比，-1 减小

static void MPPT_ResetWindow(uint32_t now)
{
    mppt_changed_ms = now;
    mppt_sample_ms = now;
    mppt_power_sum = 0U;
    mppt_sample_count = 0U;
}

static void MPPT_Fail(mppt_fault_t fault)
{
    PWR8X_Stop();
    mppt_fault = fault;
    mppt_state = MPPT_FAULT; // 锁存故障
}

void PWR8X_MPPT_Init(void)
{
    PWR8X_Stop();
    mppt_fault = MPPT_FAULT_NONE;
    mppt_power_mw = 0U;
    mppt_have_previous = FALSE;
    mppt_previous_power = 0U;
    mppt_direction = 1;
    MPPT_ResetWindow(SysTick_GetTick());

    if (PWR8X_MCU_ONLY_TEST || !MPPT_ENABLE) {
        return;
    }
    /* 拒绝缺失参数和无效范围，不猜测实板启动条件。 */
    if ((MPPT_PWM_HZ == 0U) ||
        (MPPT_DUTY_MIN >= MPPT_DUTY_MAX) || (MPPT_DUTY_MAX > 1000U) ||
        (MPPT_DUTY_START < MPPT_DUTY_MIN) || (MPPT_DUTY_START > MPPT_DUTY_MAX) ||
        (MPPT_DUTY_STEP == 0U) || (MPPT_DUTY_STEP > MPPT_DUTY_MAX - MPPT_DUTY_MIN) ||
        (MPPT_PV_MIN_MV == 0U) || (MPPT_PV_MIN_MV >= MPPT_PV_MAX_MV) ||
        (MPPT_CURRENT_MAX_MA == 0U) || (MPPT_MIN_SAMPLES == 0U) ||
        (MPPT_PERIOD_MS > 60000U) || (MPPT_SETTLE_MS >= MPPT_PERIOD_MS) ||
        (MPPT_MIN_SAMPLES > MPPT_PERIOD_MS - MPPT_SETTLE_MS)) {
        MPPT_Fail(MPPT_FAULT_CONFIG);
        return;
    }
    mppt_state = MPPT_WAIT_PV;
}

void PWR8X_MPPT_Update(void)
{
    uint32_t now;
    uint32_t elapsed; //使用时间
    uint32_t voltage;
    uint32_t current;
    int64_t delta_power;
    int32_t next_duty;

    // 测试模式和未启用模式继续显示采样乘积，但不调节输出。
    if (mppt_state == MPPT_DISABLED) {
        if (adc_ok) {
            mppt_power_mw = (uint32_t)((uint64_t)pv_mv * current_ma / 1000U);
        }
        return;
    }
    if (mppt_state == MPPT_FAULT) {
        return;
    }
    if (!adc_ok || adc_saturated) {
        MPPT_Fail(MPPT_FAULT_ADC);
        return;
    }
		
		// 每次采样都检查限值
    voltage = pv_mv;
    current = current_ma;
    if (voltage >= MPPT_PV_MAX_MV) {
        MPPT_Fail(MPPT_FAULT_OVERVOLTAGE);
        return;
    }
    if (current >= MPPT_CURRENT_MAX_MA) {
        MPPT_Fail(MPPT_FAULT_OVERCURRENT);
        return;
    }
    if (voltage < MPPT_PV_MIN_MV) {
        if (mppt_state == MPPT_TRACKING) {
            MPPT_Fail(MPPT_FAULT_UNDERVOLTAGE);
        }
        return; 
    }

		//检查PWM参数，准备开始追踪
    now = SysTick_GetTick();
    if (mppt_state == MPPT_WAIT_PV) {
        if (!PWM_Start(MPPT_PWM_HZ) || !PWM_SetDuty(MPPT_DUTY_START)) {
            MPPT_Fail(MPPT_FAULT_PWM);
            return;
        }
        mppt_duty = MPPT_DUTY_START;
        GPIO_Shutdown(FALSE); 
        mppt_state = MPPT_TRACKING;
        MPPT_ResetWindow(now);
        return;
    }

		
		// 等待滤波和功率级稳定，再对随后采样的功率求平均
    elapsed = (uint32_t)(now - mppt_changed_ms);
    if ((elapsed <= MPPT_SETTLE_MS) || (now == mppt_sample_ms)) {
        return;
    }
    mppt_sample_ms = now;
    mppt_power_sum += (uint64_t)voltage * current;
    ++mppt_sample_count;
    if ((elapsed < MPPT_PERIOD_MS) || (mppt_sample_count < MPPT_MIN_SAMPLES)) {
        return;
    }
    mppt_power_mw = (uint32_t)(mppt_power_sum / mppt_sample_count / 1000U);

		// 根据前一次基准，判断PWM占空比增减或减少
    delta_power = (int64_t)mppt_power_mw - mppt_previous_power;
    if (!mppt_have_previous ||
        (delta_power > (int64_t)MPPT_POWER_DEADBAND_MW) ||
        (delta_power < -(int64_t)MPPT_POWER_DEADBAND_MW)) {
        if (mppt_have_previous && (delta_power < 0)) {
            mppt_direction = -mppt_direction;
        }
        mppt_previous_power = mppt_power_mw;
        mppt_have_previous = TRUE;
    }

    // 到达占空比边界后，改变增减方向
    if (((mppt_duty >= MPPT_DUTY_MAX) && (mppt_direction > 0)) ||
        ((mppt_duty <= MPPT_DUTY_MIN) && (mppt_direction < 0))) {
        mppt_direction = -mppt_direction;
    }
				
		// 改变PA3输出占空比
    next_duty = (int32_t)mppt_duty + mppt_direction * (int32_t)MPPT_DUTY_STEP;
    if (next_duty > (int32_t)MPPT_DUTY_MAX) {
        next_duty = MPPT_DUTY_MAX;
    } else if (next_duty < (int32_t)MPPT_DUTY_MIN) {
        next_duty = MPPT_DUTY_MIN;
    }
    if (!PWM_SetDuty((uint16_t)next_duty)) {
        MPPT_Fail(MPPT_FAULT_PWM);
        return;
    }
    mppt_duty = (uint16_t)next_duty;
    MPPT_ResetWindow(now);
}

/* 跨模块整板操作；各外设实现在自己的 .c 文件中。 */
void PWR8X_Stop(void)
{
    GPIO_Shutdown(TRUE);
    PWM_Stop();
    GPIO_Relay(FALSE);
    mppt_duty = 0U;
    mppt_state = MPPT_DISABLED;
    mppt_have_previous = FALSE;
}
