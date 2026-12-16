#ifndef __TASK_APP_H
#define __TASK_APP_H

#include "stm32f10x.h"
#include "task_scheduler.h"


// 任务ID枚举（不超过 TASK_MAX_COUNT）
typedef enum {
    TASK_LED = 0,
    TASK_BT,
    TASK_IDLE_MODE,
    TASK_TRACK_MODE,
    TASK_DISPLAY,
    TASK_ULTRASOUND,
    TASK_AVOID_MODE,
    TASK_FOLLOW_MODE,
    TASK_BATTERY,
    TASK_COUNT
} TaskId_e;



// 系统模式枚举
typedef enum {
    IDLE_MODE = 0,
    TRACK_MODE,
    AVOID_MODE,
    FOLLOW_MODE,
    MODE_COUNT
} SystemMode_e;



// 模式名称数组
extern const char* modeNames[MODE_COUNT];
// 当前系统模式
extern volatile SystemMode_e systemCurrentMode;

// 任务应用初始化
void TaskApp_Init(void);
// 切换系统模式
void TaskApp_SwitchMode(SystemMode_e mode);

#endif
