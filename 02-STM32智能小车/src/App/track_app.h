#ifndef __TRACK_APP_H
#define __TRACK_APP_H	 
#include "stm32f10x.h"

/* 传感器数量配置 - 取消注释启用对应的传感器数量 */
#define TRACK_SENSOR_NUM_4
//#define TRACK_SENSOR_NUM_8

/* 原地旋转速度参数 */
#define SPEED_SPIN                     1600    // 原地旋转速度

/* 丢线搜索速度 */
#define SPEED_SEARCH                   1800    // 丢线时搜索速度

/* 丢线检测阈值 */
#define LOST_LINE_THRESHOLD            5       // 连续丢线帧数阈值

/* 倒计时启动设置 */
#define ENABLE_COUNTDOWN_START         0       // 是否启用倒计时启动 1=启用 0=禁用
#define COUNTDOWN_DURATION_MS          5000    // 倒计时时长(毫秒) 默认5秒

/* 交叉路口检测 */
#define ENABLE_CROSSING_DETECTION      0       // 是否启用交叉路口检测 1=启用 0=禁用

/* 障碍物检测设置 */
#define ENABLE_OBSTACLE_DETECTION      1       // 是否启用障碍物检测 1=启用 0=禁用
#define OBSTACLE_DISTANCE_THRESHOLD    15.0f   // 障碍物距离阈值(厘米) 默认15cm

typedef enum {
    STATE_COUNTDOWN,           // 倒计时状态
    STATE_NORMAL_TRACKING,     // 正常循迹状态
    STATE_TURNING_LEFT,        // 左转状态
    STATE_TURNING_RIGHT,       // 右转状态
    STATE_STOPPED,             // 停止状态
    STATE_OBSTACLE_AVOIDING    // 避障状态
} CarState_e;

#if defined TRACK_SENSOR_NUM_4

#define SPEED_FORWARD                  1400    // 前进速度

/* 小角度转向速度参数（左右共用）*/
#define SPEED_SMALL_TURN_SLOW         0       // 转向时慢速侧轮子速度
#define SPEED_SMALL_TURN_FAST         1800    // 转向时快速侧轮子速度

/* 强转预检测速度 */
#define SPEED_STRONG_TURN_PRECHECK     2000    // 强转预检测时的速度

#endif  // defined TRACK_SENSOR_NUM_4


#if defined TRACK_SENSOR_NUM_8

// PID相关参数定义
#define PID_SPEED_MAX  5000   // PID速度上限
#define PID_SPEED_MIN  -2000  // PID速度下限

// 强转向参数
#define PID_BASE_SPEED                 1800   // PID基础速度

#endif  // defined TRACK_SENSOR_NUM_8

void TrackMode_Task(void);  // 循迹模式任务

const char* Track_SensorToBinary(uint8_t sensors);  // 传感器值转二进制字符串
uint8_t Track_GetSensors(void);  // 获取当前传感器值
uint8_t ReadSensors_4Way(void);
uint8_t ReadSensors_8Way(void);


#endif
