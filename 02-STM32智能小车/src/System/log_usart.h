#ifndef __LOG_USART_H
#define __LOG_USART_H
#include "stdio.h"    
#include "stm32f10x.h"

/* ===============================================
 * 模式选择开关
 * 取消注释其中一行选择工作模式
 * =============================================== */
//#define BT_MODE_LOG       // 蓝牙串口LOG模式，启用后手机端暂时不要关心BT_Task收到的数据
#define USART_MODE_LOG    // Debug有线串口LOG模式

/* 总调试开关 1-启用 0-禁用 */
#define LOG_ENABLE          1

/* 分级调试开关 */
#define LOG_LEVEL_ERROR     1   // 错误信息
#define LOG_LEVEL_INFO      1   // 普通信息
#define LOG_LEVEL_DEBUG     1   // 调试信息
#define LOG_LEVEL_FUNC      0   // 函数追踪


// 方式1：简单判断模式
#ifdef USART_MODE_LOG
    // 手机控制模式：通过串口1输出日志
    #define LOG_OUTPUT(format, ...)   printf(format, ##__VA_ARGS__)
#elif defined(BT_MODE_LOG)
    // 日志模式：通过蓝牙模块输出日志
    #include "bt_driver.h"
    #define LOG_OUTPUT(format, ...)   BT_Printf(format, ##__VA_ARGS__)

#endif

/* 基础打印函数（自动选择输出方式） */
#if LOG_ENABLE
    #define LOG_PRINT(format, ...)   LOG_OUTPUT(format, ##__VA_ARGS__)
#else
    #define LOG_PRINT(format, ...)   ((void)0)
#endif

/* 分级调试打印 */

// 硬件错误、断言失败
#if LOG_ENABLE && LOG_LEVEL_ERROR  
#define LOG_ERROR(format, ...)  LOG_PRINT("[ERROR] " format "\r\n", ##__VA_ARGS__)  
#else
#define LOG_ERROR(format, ...)   ((void)0)
#endif

// 系统状态、启动日志、关键信息(中低频)
#if LOG_ENABLE && LOG_LEVEL_INFO
#define LOG_INFO(format, ...)   LOG_PRINT("[INFO] " format "\r\n", ##__VA_ARGS__)   
#else
#define LOG_INFO(format, ...)   ((void)0)
#endif

// 开发期变量追踪、逻辑调试(高频)
#if LOG_ENABLE && LOG_LEVEL_DEBUG
#define LOG_DEBUG(format, ...)  LOG_PRINT("[DEBUG] " format "\r\n", ##__VA_ARGS__)  
#else
#define LOG_DEBUG(format, ...)  ((void)0)
#endif
    
// 函数调用栈深度跟踪
#if LOG_ENABLE && LOG_LEVEL_FUNC
#define LOG_FUNC()             LOG_PRINT("[FUNC] %s@%d\r\n", __func__, __LINE__)
#else
#define LOG_FUNC()             ((void)0)
#endif 

void LOG_USART_Init(uint32_t bound); //串口打印初始化

#endif


