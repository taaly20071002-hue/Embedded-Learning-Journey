#include "stm32f10x.h"    // Device header
uint16_t SensorCount;
void CountSensor_Init()
{
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);
	
		GPIO_InitTypeDef GPIO_InitStructure;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14;
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
		GPIO_Init(GPIOB,&GPIO_InitStructure);
	
	  GPIO_EXTILineConfig(GPIO_PortSourceGPIOB,GPIO_PinSource14);
		EXTI_InitTypeDef EXTI_InitStructure;
		EXTI_InitStructure.EXTI_Line = EXTI_Line14;
		EXTI_InitStructure.EXTI_LineCmd = ENABLE;
		EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt ;
		EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
		EXTI_Init(&EXTI_InitStructure);
		 
		NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
		NVIC_InitTypeDef NVIC_Structure;
		NVIC_Structure.NVIC_IRQChannel = EXTI15_10_IRQn ;
		NVIC_Structure.NVIC_IRQChannelCmd = ENABLE;
		NVIC_Structure.NVIC_IRQChannelPreemptionPriority =1 ;
		NVIC_Structure.NVIC_IRQChannelSubPriority = 1;
		NVIC_Init(&NVIC_Structure);
}
uint16_t CountSensor_Get()
{
		return SensorCount;
}
void EXTI15_10_IRQHandler()
{
		if(EXTI_GetITStatus(EXTI_Line14) == SET)
		{
			
			SensorCount++;
			EXTI_ClearFlag(EXTI_Line14);
		}
		
}