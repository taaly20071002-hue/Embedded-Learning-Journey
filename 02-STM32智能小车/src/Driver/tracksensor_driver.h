#ifndef __TRACKSENSOR_DRIVER_H
#define __TRACKSENSOR_DRIVER_H	 
#include "stm32f10x.h"

// 传感器检测宏
#define SENSOR1_DETECTED   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_12) 
#define SENSOR2_DETECTED   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_13)
#define SENSOR3_DETECTED   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_14) 
#define SENSOR4_DETECTED   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15)
#define SENSOR5_DETECTED   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) 
#define SENSOR6_DETECTED   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_3)
#define SENSOR7_DETECTED   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_4) 
#define SENSOR8_DETECTED   GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_5)

// 传感器检测结果定义
#define BLACK_LINE                 0  // 检测到黑线
#define WHITE_LINE                 1  // 检测到白线

void TrackSensor_Driver_Init(void); // 循迹传感器驱动初始化

#endif
