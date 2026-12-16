/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V2.0.0
* 程序日期：2026.5.5
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/


/*****************************System头文件************************************/
#include "log_usart.h"
#include "delay.h"
#include "oled.h"
/*****************************Driver头文件************************************/
#include "motor_driver.h"
#include "hcsr04_driver.h"
#include "servo_driver.h"
/*******************************App头文件*************************************/
#include "avoid_app.h"
#include "ultrasound_app.h"
#include "task_scheduler.h"


// 避障相关变量
static AvoidState_e avoidState = AVOID_IDLE;
static float leftDist = 0.0f;
static float rightDist = 0.0f;
static float frontDist = 0.0f;
static uint8_t spinDirection = 0;  // 旋转方向: 0-左转, 1-右转

/**
  * @brief  避障模式任务
  * @param  无
  * @retval 无
  */
void AvoidMode_Task(void)
{
    switch (avoidState) {
        case AVOID_IDLE:
            // 空闲状态，检测前方距离
            if(Ultrasound_IsDataValid())
            {
                frontDist = Ultrasound_GetCurDistance();
                if (frontDist >= AVOID_DISTANCE || frontDist <= 0.1f) {
                    // 前方安全或无效距离，继续前进
                    Car_Forward(AVOID_FORWARD_SPEED);
                } else {
                    // 检测到障碍物，停车并开始避障
                    Car_Stop();
                    avoidState = AVOID_STOP_WAIT;
                    Task_Delay(AVOID_STOP_TIME);  // 等待停车稳定
                }
            }
            break;

        case AVOID_STOP_WAIT:
            // 停车等待完成，转向左侧测量
            Set_HorizServoAngle(-SCAN_ANGLE);
            avoidState = AVOID_MEASURE_LEFT;
            Task_Delay(SERVO_WAIT_TIME);  // 等待舵机到位
            break;

        case AVOID_MEASURE_LEFT:
            // 测量左侧距离
            if(Ultrasound_IsDataValid())
            {
                leftDist = Ultrasound_GetCurDistance();

                // 转向右侧
                Set_HorizServoAngle(SCAN_ANGLE);
                avoidState = AVOID_MEASURE_RIGHT;
                Task_Delay(SERVO_WAIT_TIME);  // 等待舵机到位
            }
            break;

        case AVOID_MEASURE_RIGHT:
            // 测量右侧距离
            if(Ultrasound_IsDataValid())
            {
                rightDist = Ultrasound_GetCurDistance();

                // 舵机复位
                Set_HorizServoAngle(0);
                avoidState = AVOID_DECISION;
                Task_Delay(SERVO_WAIT_TIME);  // 等待舵机到位
            }
            break;

        case AVOID_DECISION:
            // 决策逻辑
            if(leftDist > AVOID_DISTANCE && leftDist > rightDist) {
                // 左侧安全且距离更远，向左转向
                Car_SpinLeft(AVOID_SPIN_SPEED);
                avoidState = AVOID_TURN_COMPLETE;
                Task_Delay(AVOID_TURN_TIME);
            }
            else if(rightDist > AVOID_DISTANCE)  {
                // 右侧安全，向右转向
                Car_SpinRight(AVOID_SPIN_SPEED);
                avoidState = AVOID_TURN_COMPLETE;
                Task_Delay(AVOID_TURN_TIME);
            }
            else {
                // 两侧都不安全，先后退

                // 选择较远的一侧作为旋转方向
                spinDirection = (leftDist > rightDist) ? 0 : 1;  // 0=左, 1=右

                Car_Backward(AVOID_BACKWARD_SPEED);
                avoidState = AVOID_BACK_COMPLETE;
                Task_Delay(AVOID_BACK_TIME);
            }
            break;

        case AVOID_TURN_COMPLETE:
            // 转向完成，避障结束
            Car_Stop();
            AvoidMode_Reset();
            break;

        case AVOID_BACK_COMPLETE:
            // 后退完成，执行旋转
            Car_Stop();

            // 根据之前选择的方向旋转
            if (spinDirection == 0) {
                Car_SpinLeft(AVOID_SPIN_SPEED);
            } else {
                Car_SpinRight(AVOID_SPIN_SPEED);
            }

            avoidState = AVOID_SPIN_COMPLETE;
            Task_Delay(AVOID_SPIN_TIME);
            break;

        case AVOID_SPIN_COMPLETE:
            // 旋转完成，避障结束
            Car_Stop();
            AvoidMode_Reset();
            break;

        default:
            AvoidMode_Reset();
            break;
    }
}


/**
  * @brief  重置避障状态
  * @param  无
  * @retval 无
  */
void AvoidMode_Reset(void)
{
    avoidState = AVOID_IDLE;
    leftDist = 0.0f;
    rightDist = 0.0f;
    frontDist = 0.0f;
    spinDirection = 0;
}

/**
  * @brief  检查是否正在进行避障
  * @param  无
  * @retval 1-正在避障, 0-空闲
  */
uint8_t AvoidMode_IsBusy(void)
{
    return (avoidState != AVOID_IDLE);
}

/**
  * @brief  获取当前避障状态
  * @param  无
  * @retval 当前避障状态
  */
AvoidState_e AvoidMode_GetState(void)
{
    return avoidState;
}

