#ifndef __FOLLOW_APP_H
#define __FOLLOW_APP_H

#include "stm32f10x.h"


#define TARGET_DISTANCE        20.0f    // 目标跟随距离（厘米）
#define FOLLOW_SPEED_MAX       1800     // 电机最大速度值
#define FOLLOW_DEAD_ZONE       1.0f     // 死区范围（厘米）
#define FOLLOW_KP              200      // 比例控制系数


void FollowMode_Task(void); // 超声波跟随模式任务

#endif

