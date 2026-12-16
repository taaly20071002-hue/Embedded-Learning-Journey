#ifndef __BATTERY_APP_H
#define __BATTERY_APP_H	 
#include "stm32f10x.h"

#define LOW_BATTERY_THRESHOLD 11.0f  // 低电量阈值

void Battery_Task(void);              // 电池状态监测任务
float Get_BatteryVoltage(void);       // 获取电池电压（单位：伏特）
uint16_t Get_BatteryVoltage_Int(void); // 获取电池电压（整数形式）
uint8_t Battery_IsLow(void);          // 检查电池是否低电量
uint8_t Battery_IsDataValid(void);    // 检查电池数据是否有效

#endif
