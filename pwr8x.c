#include "pwr8x.h"

/* 跨模块整板操作；各外设实现在自己的 .c 文件中。 */
void PWR8X_Stop(void)
{
    GPIO_Shutdown(TRUE);
    PWM_Stop();
    GPIO_Relay(FALSE);
}
