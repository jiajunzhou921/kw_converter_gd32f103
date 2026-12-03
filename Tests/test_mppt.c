#include <assert.h>
#include <stdio.h>
#include "../pwr8x.h"

/* 只在本测试翻译单元覆盖实板未知参数，编译和运行真实 pwr8x.c。 */
#undef PWR8X_MCU_ONLY_TEST
#undef MPPT_ENABLE
#undef MPPT_PWM_HZ
#undef MPPT_DUTY_MIN
#undef MPPT_DUTY_START
#undef MPPT_DUTY_MAX
#undef MPPT_PV_MIN_MV
#undef MPPT_PV_MAX_MV
#undef MPPT_CURRENT_MAX_MA
#define PWR8X_MCU_ONLY_TEST MPPT_TEST_MCU_ONLY
#define MPPT_ENABLE 1
#define MPPT_PWM_HZ 10000U
#define MPPT_DUTY_MIN 100U
#define MPPT_DUTY_START 300U
#if MPPT_TEST_BAD_CONFIG
#define MPPT_DUTY_MAX 0U
#else
#define MPPT_DUTY_MAX 900U
#endif
#define MPPT_PV_MIN_MV 10000U
#define MPPT_PV_MAX_MV 50000U
#define MPPT_CURRENT_MAX_MA 20000U
#include "../pwr8x.c"

volatile uint32_t pv_mv;
volatile uint32_t current_ma;
volatile bool adc_ok;
volatile bool adc_saturated;
static uint32_t fake_tick;
static bool fake_pwm;
static bool fake_shutdown;
static bool fake_start_ok;
static bool fake_duty_ok;
static uint16_t fake_duty;
static unsigned int fake_writes;

uint32_t SysTick_GetTick(void) { return fake_tick; }
bool PWM_Start(uint32_t frequency)
{
    assert(frequency == MPPT_PWM_HZ);
    fake_pwm = fake_start_ok;
    return fake_start_ok;
}
bool PWM_SetDuty(uint16_t duty)
{
    assert(duty >= MPPT_DUTY_MIN && duty <= MPPT_DUTY_MAX);
    if (!fake_pwm || !fake_duty_ok) { return FALSE; }
    fake_duty = duty;
    ++fake_writes;
    return TRUE;
}
void PWM_Stop(void) { fake_pwm = FALSE; fake_duty = 0U; }
void GPIO_Shutdown(bool stop) { fake_shutdown = stop; }
void GPIO_Relay(bool on) { assert(!on); }

static void reset_test(uint32_t tick)
{
    fake_tick = tick;
    fake_writes = 0U;
    fake_start_ok = TRUE;
    fake_duty_ok = TRUE;
    pv_mv = 20000U;
    current_ma = 5000U;
    adc_ok = TRUE;
    adc_saturated = FALSE;
    PWR8X_MPPT_Init();
}

#if !MPPT_TEST_MCU_ONLY && !MPPT_TEST_BAD_CONFIG
static void start_test(uint32_t tick)
{
    reset_test(tick);
    assert(mppt_state == MPPT_WAIT_PV && fake_shutdown && !fake_pwm);
    PWR8X_MPPT_Update();
    assert(mppt_state == MPPT_TRACKING && !fake_shutdown && fake_pwm);
    assert(mppt_duty == MPPT_DUTY_START);
}

static void advance(uint32_t ms)
{
    uint32_t i;
    for (i = 0U; i < ms; ++i) {
        ++fake_tick;
        PWR8X_MPPT_Update();
    }
}

static void check_fault(mppt_fault_t fault)
{
    PWR8X_MPPT_Update();
    assert(mppt_state == MPPT_FAULT && mppt_fault == fault);
    assert(fake_shutdown && !fake_pwm && mppt_duty == 0U);
    pv_mv = 20000U;
    current_ma = 5000U;
    adc_ok = TRUE;
    adc_saturated = FALSE;
    advance(500U);
    assert(mppt_state == MPPT_FAULT && !fake_pwm);
}

static void check_curve(int32_t peak)
{
    unsigned int i;
    int32_t difference;
    start_test(0U);
    for (i = 0U; i < 300U; ++i) {
        difference = (int32_t)mppt_duty - peak;
        current_ma = (uint32_t)(10000 - difference * difference / 30);
        advance(MPPT_PERIOD_MS);
        assert(mppt_state == MPPT_TRACKING);
        assert(mppt_duty >= MPPT_DUTY_MIN && mppt_duty <= MPPT_DUTY_MAX);
    }
    difference = (int32_t)mppt_duty - peak;
    assert(difference >= -40 && difference <= 40);
}
#endif

int main(void)
{
#if MPPT_TEST_MCU_ONLY
    reset_test(0U);
    PWR8X_MPPT_Update();
    assert(mppt_state == MPPT_DISABLED && !fake_pwm && fake_shutdown);
    assert(fake_writes == 0U && mppt_power_mw == 100000U);
    puts("PASS: MCU test mode blocks PWM; mV*mA/1000 units verified");
#elif MPPT_TEST_BAD_CONFIG
    reset_test(0U);
    assert(mppt_state == MPPT_FAULT && mppt_fault == MPPT_FAULT_CONFIG);
    assert(fake_writes == 0U && !fake_pwm && fake_shutdown);
    puts("PASS: invalid board parameters block startup");
#else
    unsigned int i;
    uint16_t duty;
    unsigned int writes;

    reset_test(0U);
    pv_mv = MPPT_PV_MIN_MV - 1U;
    PWR8X_MPPT_Update();
    assert(mppt_state == MPPT_WAIT_PV && !fake_pwm);

    start_test(0U);
    advance(MPPT_SETTLE_MS);
    assert(mppt_sample_count == 0U);
    advance(MPPT_PERIOD_MS - MPPT_SETTLE_MS);
    assert(mppt_power_mw == 100000U && mppt_duty == 305U);
    current_ma = 6000U;
    advance(MPPT_PERIOD_MS);
    assert(mppt_duty == 310U); /* 功率上升，沿用方向 */
    current_ma = 4000U;
    advance(MPPT_PERIOD_MS);
    assert(mppt_duty == 305U); /* 功率下降，反向 */

    start_test(0U);
    advance(MPPT_PERIOD_MS);
    current_ma = 4998U; advance(MPPT_PERIOD_MS);
    current_ma = 4996U; advance(MPPT_PERIOD_MS);
    duty = mppt_duty;
    current_ma = 4994U; advance(MPPT_PERIOD_MS);
    assert(mppt_duty < duty); /* 累计下降超过死区后仍能反向 */

    start_test(0U);
    advance(99U);
    writes = fake_writes;
    for (i = 0U; i < 1000U; ++i) { PWR8X_MPPT_Update(); }
    assert(fake_writes == writes); /* 同一 tick 不重复取样或调节 */
    advance(1U);
    assert(fake_writes == writes + 1U);

    start_test(0U);
    for (i = 0U; i < 500U; ++i) {
        advance(MPPT_PERIOD_MS);
        assert(fake_duty >= MPPT_DUTY_MIN && fake_duty <= MPPT_DUTY_MAX);
    }
    check_curve(600);
    check_curve(200); /* 初始扰动远离峰值，也能回头 */
    start_test(UINT32_MAX - 50U);
    advance(MPPT_PERIOD_MS);
    assert(mppt_duty == 305U && mppt_power_mw == 100000U);

    start_test(0U); adc_ok = FALSE; check_fault(MPPT_FAULT_ADC);
    start_test(0U); adc_saturated = TRUE; check_fault(MPPT_FAULT_ADC);
    start_test(0U); pv_mv = MPPT_PV_MIN_MV - 1U; check_fault(MPPT_FAULT_UNDERVOLTAGE);
    start_test(0U); pv_mv = MPPT_PV_MAX_MV; check_fault(MPPT_FAULT_OVERVOLTAGE);
    start_test(0U); current_ma = MPPT_CURRENT_MAX_MA; check_fault(MPPT_FAULT_OVERCURRENT);
    reset_test(0U); fake_start_ok = FALSE; check_fault(MPPT_FAULT_PWM);
    reset_test(0U); fake_duty_ok = FALSE; check_fault(MPPT_FAULT_PWM);
    start_test(0U); fake_duty_ok = FALSE; advance(MPPT_PERIOD_MS);
    check_fault(MPPT_FAULT_PWM);
    start_test(0U); PWR8X_Stop(); advance(500U);
    assert(mppt_state == MPPT_DISABLED && !fake_pwm && fake_shutdown);
    puts("PASS: P&O direction, averaging, deadband, timing, bounds, two power curves,");
    puts("      tick rollover, ADC/voltage/current/PWM faults and latched stop");
#endif
    return 0;
}
