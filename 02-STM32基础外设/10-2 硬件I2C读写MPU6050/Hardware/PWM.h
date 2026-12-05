#ifndef __PWM_H__
#define __PWM_H__
void PWM_Init();
void PWM_SetCompare1(uint16_t Compare); //change  TIM2-CCR
void TIM_SetPrescaler(uint16_t Prescaler);
#endif