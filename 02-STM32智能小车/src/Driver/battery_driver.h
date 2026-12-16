#ifndef __BAT_DRIVER_H
#define __BAT_DRIVER_H	 
#include "stm32f10x.h"

#define ADC_SAMPLE_TIMES 8  // 采样次数（推荐8-32次平均）

void Battery_Driver_Init(void); // 电池电压检测驱动初始化
float Acq_BatteryVoltage(void); // 采集电池电压（单位：伏特）


#endif
