/**************************************匠芯智嵌|版权所有***********************************
                                            声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V2.0.0
* 程序日期：2026.5.5
* 版权所有：济南匠芯智嵌电子科技有限公司
******************************************************************************************/


/*****************************System头文件**********************************/
#include "oled.h"
#include "log_usart.h"
#include "task_scheduler.h"
#include "task_app.h"
/*****************************Driver头文件**********************************/
#include "battery_driver.h"
#include "led_driver.h"
/*******************************App头文件***********************************/
#include "battery_app.h"


float curBatteryVoltage = 0;  // 当前电池电压
static uint8_t batteryDataValid = 0;  // 电池数据有效标志

/**
  * @brief  电池任务
  * @param  无
  * @retval 无
  */
void Battery_Task(void)
{
    curBatteryVoltage = Acq_BatteryVoltage();  // 采集电池电压
    
    // 12V锂电池合理范围：8V ~ 13V（锂电满电12.6V，放电截止9V）
    if (curBatteryVoltage >= 8.0f && curBatteryVoltage <= 13.0f) {
        batteryDataValid = 1;  // 电压正常，标记数据有效
    } else {
        batteryDataValid = 0;  // 电压异常，标记数据无效
        LOG_ERROR("Invalid voltage: %.2fV", curBatteryVoltage);
    }
    
    // 根据电池状态控制LED任务
    if (Battery_IsLow() && batteryDataValid) {
        Scheduler_EnableTask(TASK_LED);  // 低电量时启用LED任务（闪烁）
    } else {
        Scheduler_DisableTask(TASK_LED);  // 电量正常时禁用LED任务
        LED_OFF;  // 同时关闭LED
    }
    
    LOG_DEBUG("BAT:%.2f", curBatteryVoltage);  // 记录电压日志
}

/**
  * @brief  获取电池电压（单位：伏特）
  * @param  无
  * @retval 电池电压值
  */
float Get_BatteryVoltage(void)
{
    return curBatteryVoltage;  // 返回当前电池电压
}

/**
  * @brief  检查电池是否低电量
  * @param  无
  * @retval 1-低电量, 0-电量正常
  */
uint8_t Battery_IsLow(void)
{
    return (curBatteryVoltage < LOW_BATTERY_THRESHOLD) ? 1 : 0;  // 判断是否低于阈值
}

/**
  * @brief  检查电池数据是否有效
  * @param  无
  * @retval 1-数据有效, 0-数据无效
  */
uint8_t Battery_IsDataValid(void)
{
    return batteryDataValid;  // 返回电池数据有效标志
}
