#ifndef __ULTRASOUND_APP_H
#define __ULTRASOUND_APP_H
#include "stm32f10x.h"

typedef enum {
    ULTRASOUND_IDLE = 0,  // 空闲状态
    ULTRASOUND_WAITING_ECHO  // 等待回波状态
} UltrasoundState_e;

#define EMERGENCY_DISTANCE 20.0f  // 紧急停止距离(cm)

float Ultrasound_GetCurDistance(void);       // 获取当前测量距离
uint8_t Ultrasound_IsDataValid(void);        // 检查数据是否有效
void Ultrasound_ClearDataValid(void);        // 清除数据有效标志
uint8_t SafetyDist_Check(void);              // 安全距离检查
void Ultrasound_Task(void);                  // 超声波测量任务

#endif
