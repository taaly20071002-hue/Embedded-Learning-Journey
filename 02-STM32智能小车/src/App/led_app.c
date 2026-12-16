#include "led_app.h"
#include "led_driver.h"

/**
  * @brief  LED任务
  *         每隔500ms翻转LED状态，实现1Hz闪烁
  * @param  无
  * @retval 无
  */
void LED_Task(void)
{
    LED_TOGGLE;  // 直接翻转LED状态
}
