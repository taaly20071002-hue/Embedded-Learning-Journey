#ifndef __TASK_SCHEDULER_H
#define __TASK_SCHEDULER_H

#include "stm32f10x.h"

// 最大任务数，可根据项目需要调整
#define TASK_MAX_COUNT  10

// 任务ID类型
typedef uint8_t TaskId_t;

// 任务结构体定义
typedef struct {
    uint8_t  enabled;      // 任务使能标志：1=使能, 0=禁用
    uint8_t  run;          // 任务就绪标志：1=就绪可执行, 0=未就绪
    uint32_t timCount;     // 当前计时计数器，递减到0时任务就绪
    uint32_t timPeriod;    // 任务执行周期（毫秒）
    uint32_t delayCount;   // 任务延迟计数器，大于0时任务暂停执行
    void     (*pTask)(void);  // 任务函数指针
}Task_t;

// 系统时间（毫秒）
extern volatile uint32_t sysTime;
// 任务数组
extern Task_t tasks[TASK_MAX_COUNT];

// 创建任务
void Scheduler_CreateTask(TaskId_t id, void (*pTask)(void), uint32_t timPeriod);
// 调度器运行函数
void Scheduler_Run(void);
// 任务延迟函数（非阻塞）
void Task_Delay(uint32_t delayMs);
// 获取系统当前时间
uint32_t Get_SysCurTime(void);
// 使能指定任务
void Scheduler_EnableTask(TaskId_t id);
// 禁用指定任务
void Scheduler_DisableTask(TaskId_t id);
// 触发任务立即执行
void Scheduler_TriggerTask(TaskId_t id);
// 设置任务执行周期
void Scheduler_SetPeriod(TaskId_t id, uint32_t period);
// 获取任务执行周期
uint32_t Scheduler_GetPeriod(TaskId_t id);
// 检查任务是否使能
uint8_t Scheduler_IsEnabled(TaskId_t id);
// 检查任务是否就绪
uint8_t Scheduler_IsReady(TaskId_t id);
// 打印所有任务状态（调试用）
void Scheduler_PrintStatus(void);

#endif
