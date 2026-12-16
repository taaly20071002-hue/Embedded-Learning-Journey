#ifndef __MOTOR_DRIVER_H
#define __MOTOR_DRIVER_H

#include "stm32f10x.h"

#define MOTOR_ON   1
#define MOTOR_OFF  0

#define MOTOR_PWM_PERIOD        7200    // PWM周期（高精度）
#define MOTOR_PWM_PRESCALER     1       // 预分频器
#define MOTOR_PWM_MAX_VALUE     (MOTOR_PWM_PERIOD - 1)  // 最大PWM值：7199

void Motor_Driver_Init(void);                     // 电机驱动初始化
uint16_t Motor_PercentToRaw(uint8_t percent);     // 百分比转速转原始PWM值
void Car_Forward(uint16_t pwmSpeed);              // 前进驱动
void Car_Backward(uint16_t pwmSpeed);             // 后退驱动
void Car_SpinLeft(uint16_t pwmSpeed);             // 原地左转
void Car_SpinRight(uint16_t pwmSpeed);            // 原地右转
void Car_TurnLeft(uint16_t leftSpeed, uint16_t rightSpeed);  // 差速左转弯
void Car_TurnRight(uint16_t leftSpeed, uint16_t rightSpeed); // 差速右转弯
void Car_SetSpeed(int16_t leftSpeed, int16_t rightSpeed);    // 设置电机速度（差速控制）
void Car_Stop(void);                              // 停止驱动

#endif
