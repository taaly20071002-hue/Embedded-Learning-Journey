#include "stm32f10x.h"                  // Device headervoid Buzzer_Init()
void NightSensor_Init()
{
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
		GPIO_InitTypeDef GPIO_InitStructure;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
		GPIO_Init(GPIOA,&GPIO_InitStructure);
	
		GPIO_SetBits(GPIOB,GPIO_Pin_12);  
}
uint8_t NightSensor_Get()
{

		return GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_13);
}