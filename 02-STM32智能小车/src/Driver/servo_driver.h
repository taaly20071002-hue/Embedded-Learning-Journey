#ifndef __SERVO_DRIVER_H
#define __SERVO_DRIVER_H	 

#include "stm32f10x.h"

// 只需修改中心脉冲值，范围会自动计算
#define CENTER_PULSE  1550   // 初始舵机不正，可以微调该宏纠正

// 根据中心脉冲，自动计算并选择安全的单边脉冲范围
#define PULSE_RANGE   ((CENTER_PULSE - 500) < (2500 - CENTER_PULSE) ? (CENTER_PULSE - 500) : (2500 - CENTER_PULSE))

void Servo_Driver_Init(void);       // 舵机驱动初始化
void Set_HorizServoAngle(int8_t angle); // 设置横向舵机角度

#endif
