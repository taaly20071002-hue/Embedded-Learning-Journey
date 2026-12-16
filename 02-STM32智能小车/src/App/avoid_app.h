#ifndef __AVOID_APP_H
#define __AVOID_APP_H
#include "stm32f10x.h"

// 定义避障状态
typedef enum {
    AVOID_IDLE = 0,        // 空闲状态
    AVOID_STOP_WAIT,       // 停车等待
    AVOID_MEASURE_LEFT,    // 测量左侧
    AVOID_MEASURE_RIGHT,   // 测量右侧
    AVOID_DECISION,        // 决策
    AVOID_TURN_COMPLETE,   // 转向完成
    AVOID_BACK_COMPLETE,   // 后退完成
    AVOID_SPIN_COMPLETE    // 旋转完成
} AvoidState_e;

// 常量定义
#define AVOID_DISTANCE     20.0f   // 避障触发距离(cm)
#define AVOID_STOP_TIME    200     // 停车等待时间(ms)
#define AVOID_TURN_TIME    600     // 转向时间(ms)
#define AVOID_BACK_TIME    800     // 后退时间(ms)
#define AVOID_SPIN_TIME    800     // 旋转时间(ms)
#define SCAN_ANGLE         60      // 舵机扫描角度(°)
#define SERVO_WAIT_TIME    500     // 舵机转动等待时间(ms)

// 速度参数
#define AVOID_FORWARD_SPEED   1400  // 避障模式直行速度
#define AVOID_BACKWARD_SPEED  1600  // 避障模式后退速度
#define AVOID_SPIN_SPEED      1600  // 避障模式旋转速度


void AvoidMode_Task(void);       // 避障模式任务
void AvoidMode_Reset(void);      // 重置避障状态
uint8_t AvoidMode_IsBusy(void);  // 检查是否正在避障
AvoidState_e AvoidMode_GetState(void); // 获取当前避障状态

#endif
