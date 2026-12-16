/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.1.0
* 程序日期：2026.3.18
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/

/*****************************System头文件************************************/
#include "log_usart.h"
#include "delay.h"
#include "oled.h"
#include "utils_math.h"
/*****************************Driver头文件************************************/
#include "motor_driver.h"
#include "hcsr04_driver.h"
#include "servo_driver.h"
/*******************************App头文件*************************************/
#include "follow_app.h"
#include "ultrasound_app.h"

/**
  * @brief  跟随模式任务
  * @param  无
  * @retval 无
  */
void FollowMode_Task(void)
{
    if(Ultrasound_IsDataValid())
    {
        float frontDist = Ultrasound_GetCurDistance();
        // 1. 计算误差
        int error = frontDist - TARGET_DISTANCE;
        if(Abs(error) < FOLLOW_DEAD_ZONE) // 死区范围内
        {
            Car_Stop();
            LOG_DEBUG("In dead zone, stop");
            return;
        }

        // 2. 根据误差计算速度值
        int speed = Abs(FOLLOW_KP * error);
        speed = Constrain_Int(speed, 0, FOLLOW_SPEED_MAX); // 速度限幅

        // 3. 根据误差方向决定前进或后退
        if(error > 0)
        {
            Car_Forward(speed); // 距离太远，前进
            LOG_DEBUG("Too far, forward speed:%d", speed);
        }
        else
        {
            Car_Backward(speed); // 距离太近，后退
            LOG_DEBUG("Too close, backward speed:%d", speed);
        }
    }
}

