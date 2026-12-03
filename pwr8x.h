#ifndef PWR8X_H
#define PWR8X_H

/* 统一包含各模块头文件，main 只需包含本文件。 */
#include "gpio.h"
#include "adc.h"
#include "pwm.h"
#include "systick.h"

/* 实板参数尚未确认，默认不启动 MPPT；MCU 测试模式下也始终禁止启动。
 * PA2 为 PV_IN -> 功率级 -> PV_G 回流电流；启用前确认 U5 给定和停机极性、负载可吸收功率。
 * 以下 0 值必须按实板填写，不能直接把 MPPT_ENABLE 改成 1 使用。
 */
#define MPPT_ENABLE                  0      
#define MPPT_PWM_HZ                  0U     // 给PA3的PWM频率
#define MPPT_DUTY_MIN                0U     // 允许的最小占空比 ，千分比
#define MPPT_DUTY_START              0U     // 启动时的初始占空比 ，千分比
#define MPPT_DUTY_MAX                0U     // 允许的最大占空比 ，千分比
#define MPPT_PV_MIN_MV               0U     // PV 启动电压下限，单位 mV
#define MPPT_PV_MAX_MV               0U     // PV 过压阈值，单位 mV
#define MPPT_CURRENT_MAX_MA          0U     // PV 输入过流阈值，单位 mA

/* 算法初始调试值，需按给定滤波和功率级响应调整，并非已验证的板级参数。 */
#define MPPT_PERIOD_MS               100U   // 两次占空比调节的最短间隔
#define MPPT_SETTLE_MS               20U    // 改变占空比后的稳定等待时间
#define MPPT_MIN_SAMPLES             16U    // 每轮功率平均所需的最少样本组数
#define MPPT_DUTY_STEP               5U     // 每次占空比扰动步长，千分比
#define MPPT_POWER_DEADBAND_MW       100U   // 功率比较死区

typedef enum {
    MPPT_DISABLED = 0,        
    MPPT_WAIT_PV, 
    MPPT_TRACKING,  // 已启动，按采样功率改变占空比
    MPPT_FAULT   // 故障停机 
} mppt_state_t;

typedef enum {
    MPPT_FAULT_NONE = 0,        // 无 MPPT 故障
    MPPT_FAULT_CONFIG,          // 参数缺失、越界或相互矛盾
    MPPT_FAULT_ADC,             // ADC 数据无效或至少一路满量程
    MPPT_FAULT_UNDERVOLTAGE,    // 跟踪过程中 PV 电压低于下限
    MPPT_FAULT_OVERVOLTAGE,     // PV 电压达到或超过过压阈值
    MPPT_FAULT_OVERCURRENT,     // PV 输入电流达到或超过过流阈值
    MPPT_FAULT_PWM              // PWM 启动或占空比设置失败
} mppt_fault_t;

/* Keil Watch：功率按 mV*mA/1000 得到 mW */
extern volatile mppt_state_t mppt_state;   // 当前 MPPT 运行状态
extern volatile mppt_fault_t mppt_fault;   // 锁存的 MPPT 故障原因
extern volatile uint16_t mppt_duty;        // 当前已下发的 PWM 占空比，千分比
extern volatile uint32_t mppt_power_mw;    // 输入功率，mW

void PWR8X_MPPT_Init(void); 
void PWR8X_MPPT_Update(void);
void PWR8X_Stop(void); // 测试模式保留 PA6 高阻、PA3/PB9 低

#endif
