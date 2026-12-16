/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V2.0.0
* 程序日期：2026.5.5
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/

/*****************************System头文件************************************/
#include "delay.h"
#include "log_usart.h"
/*****************************Driver头文件************************************/
#include "bt_driver.h"
#include "motor_driver.h"
/*******************************App头文件*************************************/
#include "bt_app.h"
#include "battery_app.h"
#include "task_app.h"
#include "ultrasound_app.h"

uint8_t carSpeedPercent = 20;  // 小车速度百分比（默认20%）
static uint32_t lastActionTime = 0;  // 最后一次收到动作指令的时间戳

/**
  * @brief  蓝牙接收任务
  * @param  无
  * @retval 无
  */
static void BT_RecvTask(void) {
    uint8_t btRxData;  // 存储接收到的蓝牙数据
    if(BT_ReceiveData(&btRxData)) {  // 检查是否有新数据
        switch(btRxData){  // 根据接收到的数据执行相应操作
            case 0x41:  // 'A' - 空闲模式
                TaskApp_SwitchMode(IDLE_MODE);  // 切换到空闲模式
                break;
            case 0x42:  // 'B' - 循迹模式
                TaskApp_SwitchMode(TRACK_MODE);  // 切换到循迹模式
                break;
            case 0x43:  // 'C' - 避障模式
                TaskApp_SwitchMode(AVOID_MODE);  // 切换到避障模式
                break;
            case 0x44:  // 'D' - 跟随模式
                TaskApp_SwitchMode(FOLLOW_MODE);  // 切换到跟随模式
                break;
            case 0x45:  // 'E' - 加速10%
                if (carSpeedPercent < 100) {
                    carSpeedPercent += 10;
                }
                LOG_INFO("加速: %d%%", carSpeedPercent);
                break;
            case 0x46:  // 'F' - 减速10%
                if (carSpeedPercent > 10) {
                    carSpeedPercent -= 10;
                }
                LOG_INFO("减速: %d%%", carSpeedPercent);
                break;
            case 0x47:  // 'G' - 前进
                LOG_INFO("前进");  // 记录前进日志
                Car_Forward(CAR_SPEED);  // 执行前进动作
                lastActionTime = Get_SysCurTime();
                break;
            case 0x48:  // 'H' - 原地左转
                LOG_INFO("原地左转");  // 记录原地左转日志
                Car_SpinLeft(CAR_SPEED);  // 执行原地左转动作
                lastActionTime = Get_SysCurTime();
                break;
            case 0x49:  // 'I' - 停止
                LOG_INFO("停止");  // 记录停止日志
                Car_Stop();  // 执行停止动作
                lastActionTime = 0;
                break;
            case 0x4A:  // 'J' - 原地右转
                LOG_INFO("原地右转");  // 记录原地右转日志
                Car_SpinRight(CAR_SPEED);  // 执行原地右转动作
                lastActionTime = Get_SysCurTime();
                break;
            case 0x4B:  // 'K' - 后退
                LOG_INFO("后退");  // 记录后退日志
                Car_Backward(CAR_SPEED);  // 执行后退动作
                lastActionTime = Get_SysCurTime();
                break;
            default:
                LOG_ERROR("未知指令: 0x%02X", btRxData);  // 记录未知指令日志
        }
    }
    
    /*如果只想改变小车运动状态, 屏蔽以下超时代码*/

    // 检查动作超时，超时则停止
    if (lastActionTime != 0 && (Get_SysCurTime() - lastActionTime >= BT_ACTION_TIMEOUT_MS)) {
        Car_Stop();
        lastActionTime = 0;
    }
}

/**
  * @brief  蓝牙发送任务
  * @param  无
  * @retval 无
  */
static void BT_SendTask(void) {
    static uint32_t lastTime = 0;  // 静态变量记录上次发送时间
    uint32_t curTime = Get_SysCurTime();  // 获取当前时间
    if (curTime - lastTime >= 1000) {  // 判断是否达到1秒周期
        BT_Printf(modeNames[systemCurrentMode]);  // 发送当前模式名称
        BT_Printf("\n");  // 发送换行符

        float voltage = Get_BatteryVoltage();  // 获取电池电压
        BT_Printf("Voltage: %.2fV\n", voltage);  // 发送电池电压

        float distance = Ultrasound_GetCurDistance();  // 获取距离
        BT_Printf("CurDist: %.2fcm\n", distance);  // 发送距离

        // 只在空闲模式时发送速度
        if (systemCurrentMode == IDLE_MODE) {
            BT_Printf("Speed: %d%%\n", carSpeedPercent); // 发送遥控小车当前的速度
        }

        lastTime = curTime;  // 更新上次发送时间
    }
}

/**
  * @brief  蓝牙任务
  * @param  无
  * @retval 无
  */
void BT_Task(void) {
    BT_RecvTask();  // 执行蓝牙接收任务（内含超时检查）
    BT_SendTask();  // 执行蓝牙发送任务
}

