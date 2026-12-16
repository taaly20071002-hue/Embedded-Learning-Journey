/**************************匠芯智嵌|版权所有***********************
                                                                   
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V2.0.0
* 程序日期：2026.7.19
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************/


/*****************************头文件***********************************/
#include <stdio.h>
#include "task_scheduler.h"

// 任务数组，存储所有任务信息
Task_t tasks[TASK_MAX_COUNT];

// 当前正在执行的任务ID，TASK_MAX_COUNT表示无任务执行
volatile TaskId_t curTaskId = TASK_MAX_COUNT;

// 系统时间（毫秒），在SysTick中断中递增
volatile uint32_t sysTime = 0;

/**
  * @brief  创建任务
  * @param  id: 任务ID（0到TASK_MAX_COUNT-1）
  * @param  pTask: 任务函数指针
  * @param  timPeriod: 任务执行周期(ms)
  * @retval 无
  */
void Scheduler_CreateTask(TaskId_t id, void (*pTask)(void), uint32_t timPeriod) {
    if (id >= TASK_MAX_COUNT) return;  // 检查任务ID是否有效

    tasks[id].pTask = pTask;       // 设置任务函数指针
    tasks[id].timPeriod = timPeriod;  // 设置任务执行周期
    tasks[id].timCount = timPeriod;   // 初始化计数器为周期值，确保首次执行时有正确的延迟
    tasks[id].delayCount = 0;      // 初始化延迟计数器为0
    tasks[id].enabled = 1;         // 默认使能任务
    tasks[id].run = 0;             // 任务初始状态为未就绪
}

/**
  * @brief  SysTick中断处理函数
  *         每1ms触发一次，负责更新任务计时器和系统时间
  * @param  无
  * @retval 无
  */
void SysTick_Handler(void) {    
    for (TaskId_t i = 0; i < TASK_MAX_COUNT; i++) {  // 遍历所有任务
        if (!tasks[i].enabled) continue;  // 跳过禁用的任务

        // 更新任务执行周期计数器
        if (tasks[i].timCount > 0) {  // 如果计数器未到0
            tasks[i].timCount--;       // 计数器减1
            if (tasks[i].timCount == 0) {  // 如果计数器到达0
                tasks[i].run = 1;           // 标记任务就绪
                tasks[i].timCount = tasks[i].timPeriod;  // 重置计数器，准备下一次周期
            }
        }

        // 更新任务延迟计数器（Task_Delay设置的延迟）
        if (tasks[i].delayCount > 0) {  // 如果有延迟计数
            tasks[i].delayCount--;       // 延迟计数器减1，减到0后任务可继续执行
        }
    }
    sysTime++;  // 系统时间加1毫秒
}

/**
  * @brief  调度器运行函数
  *         应在主循环中持续调用，负责执行就绪的任务
  * @param  无
  * @retval 无
  */
void Scheduler_Run(void) {
    for (TaskId_t i = 0; i < TASK_MAX_COUNT; i++) {  // 遍历所有任务
        // 跳过禁用的任务或有延迟的任务（延迟未结束时暂停执行）
        if (!tasks[i].enabled || tasks[i].delayCount > 0) {
            continue;
        }

        // 如果任务就绪（timCount递减到0）
        if (tasks[i].run) {
            tasks[i].run = 0;         // 清除就绪标志，防止重复执行
            curTaskId = i;            // 记录当前正在执行的任务ID
            tasks[i].pTask();         // 执行任务函数
            curTaskId = TASK_MAX_COUNT;   // 任务执行完毕，清除当前任务ID
        }
    }
}

/**
  * @brief  任务延迟函数（非阻塞）
  *         设置当前任务的延迟计数器，任务将暂停执行直到延迟结束
  *         注意：必须在任务函数内调用，否则无效
  * @param  delayMs: 延迟时间(ms)
  * @retval 无
  */
void Task_Delay(uint32_t delayMs) {
    if (curTaskId < TASK_MAX_COUNT) {  // 如果当前有任务在执行（curTaskId有效）
        tasks[curTaskId].delayCount = delayMs;  // 设置延迟计数
    }
}

/**
  * @brief  获取系统当前时间
  * @param  无
  * @retval 系统时间(ms)
  */
uint32_t Get_SysCurTime(void) {
    return sysTime;  // 返回系统时间（毫秒）
}

/**
  * @brief  使能指定任务
  * @param  id: 任务ID
  * @retval 无
  */
void Scheduler_EnableTask(TaskId_t id) {
    if (id < TASK_MAX_COUNT) {  // 检查任务ID是否有效
        tasks[id].enabled = 1;  // 使能任务
    }
}

/**
  * @brief  禁用指定任务
  * @param  id: 任务ID
  * @retval 无
  */
void Scheduler_DisableTask(TaskId_t id) {
    if (id < TASK_MAX_COUNT) {  // 检查任务ID是否有效
        tasks[id].enabled = 0;  // 禁用任务
        tasks[id].run = 0;      // 清除就绪标志，防止任务在禁用后仍执行
    }
}

/**
  * @brief  触发任务立即执行
  *         强制标记任务就绪，忽略当前计时状态
  * @param  id: 任务ID
  * @retval 无
  */
void Scheduler_TriggerTask(TaskId_t id) {
    if (id < TASK_MAX_COUNT) {  // 检查任务ID是否有效
        tasks[id].enabled = 1;          // 确保任务使能
        tasks[id].run = 1;              // 标记任务就绪
        tasks[id].timCount = tasks[id].timPeriod;  // 重置计数器
        tasks[id].delayCount = 0;       // 清除延迟，确保任务立即执行
    }
}

/**
  * @brief  设置任务执行周期
  * @param  id: 任务ID
  * @param  period: 新的周期(ms)，必须大于0
  * @retval 无
  */
void Scheduler_SetPeriod(TaskId_t id, uint32_t period) {
    if (id < TASK_MAX_COUNT && period > 0) {  // 检查任务ID有效且周期大于0
        tasks[id].timPeriod = period;  // 设置新周期
        tasks[id].timCount = period;   // 重置计数器，使用新周期开始计数
    }
}

/**
  * @brief  获取任务执行周期
  * @param  id: 任务ID
  * @retval 任务周期(ms)，无效ID返回0
  */
uint32_t Scheduler_GetPeriod(TaskId_t id) {
    return (id < TASK_MAX_COUNT) ? tasks[id].timPeriod : 0;  // 返回任务周期，无效ID返回0
}

/**
  * @brief  检查任务是否使能
  * @param  id: 任务ID
  * @retval 1-使能, 0-禁用
  */
uint8_t Scheduler_IsEnabled(TaskId_t id) {
    return (id < TASK_MAX_COUNT) ? tasks[id].enabled : 0;  // 返回任务使能状态
}

/**
  * @brief  检查任务是否就绪
  * @param  id: 任务ID
  * @retval 1-就绪, 0-未就绪
  */
uint8_t Scheduler_IsReady(TaskId_t id) {
    return (id < TASK_MAX_COUNT) ? tasks[id].run : 0;  // 返回任务就绪状态
}
