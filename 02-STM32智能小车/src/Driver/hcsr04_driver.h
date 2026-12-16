#ifndef __HCSR04_DRIVER_H  
#define __HCSR04_DRIVER_H  
#include "stm32f10x.h"  

#define MAX_DISTANCE 800.0f  // 定义最大测量距离为800cm

void HCSR04_Driver_Init(void);  // 超声波模块驱动初始化函数声明
void HCSR04_Trigger(void);  // 发送触发信号函数声明
uint8_t HCSR04_GetRisingEdgeFlag(void);  // 获取上升沿捕获标志函数声明
uint16_t HCSR04_GetRisingTime(void);  // 获取上升沿捕获值函数声明
uint16_t HCSR04_GetFallingTime(void);  // 获取下降沿捕获值函数声明
float HCSR04_CalcDistance(uint16_t rising, uint16_t falling);  // 计算距离函数声明
uint16_t HCSR04_GetCounter(void);  // 获取当前定时器计数值函数声明

#endif  

