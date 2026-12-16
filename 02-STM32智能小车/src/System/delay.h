#ifndef __DELAY_H
#define __DELAY_H 			   
#include "stm32f10x.h"


#define SYSTEM_CORE_CLOCK 72000000 // 系统时钟频率（72MHz）

void Delay_Nms(uint32_t ms);   // 阻塞式微秒级延时
void Delay_Nus(uint32_t us);   // 阻塞式毫秒级延时
uint32_t Get_SysCurTime(void); // 获取当前系统运行时间


#endif





























