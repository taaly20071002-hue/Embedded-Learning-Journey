#ifndef __LED_DRIVER_H
#define __LED_DRIVER_H	 
#include "stm32f10x.h"


// 宏定义开关操作，函数实现翻转
#define LED_ON           GPIO_ResetBits(GPIOC, GPIO_Pin_13)
#define LED_OFF          GPIO_SetBits(GPIOC, GPIO_Pin_13)
#define LED_TOGGLE       GPIOC->ODR ^= GPIO_Pin_13         // 翻转状态

void LED_Driver_Init(void);//LED初始化

		 				    
#endif
