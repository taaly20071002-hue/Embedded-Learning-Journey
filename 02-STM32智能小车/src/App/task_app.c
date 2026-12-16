/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2026.5.28
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/
/*****************************System头文件************************************/
#include "log_usart.h"
#include "oled.h"
/*****************************Driver头文件************************************/
#include "motor_driver.h"
/*******************************App头文件*************************************/
#include "task_app.h"
#include "led_app.h"
#include "ultrasound_app.h"
#include "avoid_app.h"
#include "follow_app.h"
#include "track_app.h"
#include "bt_app.h"
#include "battery_app.h"


volatile SystemMode_e systemCurrentMode = IDLE_MODE;  // 当前系统模式

const char* modeNames[MODE_COUNT] = {  // 模式名称数组
    "Idle Mode",
    "Track Mode",
    "Avoid Mode",
    "Follow Mode"
};

/**
  * @brief  空闲模式任务
  * @param  无
  * @retval 无
  */
void IdleMode_Task(void) {
    // 空闲模式下执行安全距离检查，防止手动控制时碰撞
    if (!SafetyDist_Check()) {  // 如果安全距离检查失败
        Car_Stop();  // 立即停止小车
//        LOG_ERROR("Collision warning in idle mode!");  // 记录错误日志
    }
}

/**
  * @brief  显示任务
  * @param  无
  * @retval 无
  */
void Display_Task(void) {
    float distance = Ultrasound_GetCurDistance();  // 获取当前测量距离
    float voltage = Get_BatteryVoltage();  // 获取电池电压

    OLED_ShowString(0, 0, modeNames[systemCurrentMode], FONT_SIZE_16);  // 显示当前模式
    
    // 显示4路/8路传感器数据（第6行，用16号字体）
    OLED_Printf(0, 2, FONT_SIZE_16, "Sensors:%s", Track_SensorToBinary(Track_GetSensors()));
    
    // 检查超声波数据有效性
    if (Ultrasound_IsDataValid()) {
        OLED_Printf(0, 4, FONT_SIZE_16, "CurDist:%6.2fcm", distance);  // 显示距离
    } else {
        OLED_ShowString(0, 4, "CurDist: ---  cm", FONT_SIZE_16);  // 显示无效提示
    }

    // 检查电池数据有效性
    if (Battery_IsDataValid()) {
        if (Battery_IsLow()) {  // 检查是否低电量
            OLED_Printf(0, 6, FONT_SIZE_16, "Low Battery!");  // 显示低电量警告
        } else {
            OLED_Printf(0, 6, FONT_SIZE_16, "Voltage:%6.2fV", voltage);  // 显示正常电压
        }
    } else {
        OLED_ShowString(0, 6, "Voltage: -.-V", FONT_SIZE_16);  // 显示无效提示
    }
}


/**
  * @brief  模式任务分发
  * @param  无
  * @retval 无
  */
static void ModeTask_Dispatch(void) {
    switch(systemCurrentMode) {  // 根据当前模式分发任务
        case IDLE_MODE:
            IdleMode_Task();  // 执行空闲模式任务
            break;
        case TRACK_MODE:
            TrackMode_Task();  // 执行循迹模式任务
            break;
        case AVOID_MODE:
            AvoidMode_Task();  // 执行避障模式任务
            break;
        case FOLLOW_MODE:
            FollowMode_Task();  // 执行跟随模式任务
            break;
        default:
            break;
    }
}


/**
  * @brief  切换系统模式
  * @param  mode: 目标模式
  * @retval 无
  */
void TaskApp_SwitchMode(SystemMode_e mode) {
    static SystemMode_e lastMode = MODE_COUNT;  // 记录上次模式

    if (mode != lastMode) {  // 如果模式发生变化
        OLED_ClearAreaByFont(0, OLED_WIDTH-1, 0, FONT_SIZE_16);  // 清除模式显示区域
        OLED_ShowString(0, 0, modeNames[mode], FONT_SIZE_16);  // 显示新模式名称
        Car_Stop();  // 停止小车
        lastMode = mode;  // 更新上次模式
    }

    systemCurrentMode = mode;  // 设置当前模式
}

/**
  * @brief  任务应用初始化
  * @param  无
  * @retval 无
  */
void TaskApp_Init(void) {
    /*创建任务数量不要超过task_scheduler.h中的TASK_MAX_COUNT*/
    
    Scheduler_CreateTask(TASK_LED, LED_Task, 500);              // 创建LED任务（500ms周期）
    Scheduler_CreateTask(TASK_BT, BT_Task, 100);                // 创建蓝牙任务（100ms周期）
    Scheduler_CreateTask(TASK_DISPLAY, Display_Task, 500);      // 创建显示任务（500ms周期）
    Scheduler_CreateTask(TASK_IDLE_MODE, ModeTask_Dispatch, 10);// 创建模式任务（10ms周期）
    Scheduler_CreateTask(TASK_ULTRASOUND, Ultrasound_Task, 20); // 创建超声波任务（20ms周期, 小于超时时间30ms）
    Scheduler_CreateTask(TASK_BATTERY, Battery_Task, 300);      // 创建电池任务（300ms周期）
    
}

