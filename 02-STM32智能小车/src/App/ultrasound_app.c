/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2026.5.5
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/

/*****************************System头文件**********************************/
#include "delay.h"
#include "log_usart.h"
#include "oled.h"
/*****************************Driver头文件**********************************/
#include "hcsr04_driver.h"
#include "motor_driver.h"
/******************************App头文件************************************/
#include "ultrasound_app.h"



static UltrasoundState_e ultrasoundState = ULTRASOUND_IDLE;  // 超声波状态机状态
static float ultrasoundDistance = 0.0f;  // 当前测量距离
static uint8_t ultrasoundDataValid = 0;  // 数据有效标志
static uint32_t ultrasoundStartTime = 0;  // 测量开始时间
static uint32_t ultrasoundTimeout = 0;  // 超时时间


/**
  * @brief  超声波测量任务
  * @param  无
  * @retval 无
  */
void Ultrasound_Task(void) {
    switch (ultrasoundState) {  // 根据状态机状态执行
        case ULTRASOUND_IDLE:  // 空闲状态
            HCSR04_Trigger();  // 发送触发信号
            ultrasoundState = ULTRASOUND_WAITING_ECHO;  // 切换到等待回波状态
            ultrasoundStartTime = Get_SysCurTime();  // 记录开始时间
            //  往返时间 = (400cm × 2) / 0.034cm/us ≈ 23529us ≈ 23.5ms
            ultrasoundTimeout = ultrasoundStartTime + 30;  // 设置30ms超时时间
            break;

        case ULTRASOUND_WAITING_ECHO:  // 等待回波状态
            if (Get_SysCurTime() > ultrasoundTimeout) {  // 检查是否超时
                ultrasoundState = ULTRASOUND_IDLE;  // 切换回空闲状态
                ultrasoundDataValid = 0;  // 超时未收到回波，数据无效
            }
            else if (HCSR04_GetRisingEdgeFlag()) {  // 检查是否捕获到回波
                uint16_t rising = HCSR04_GetRisingTime();  // 获取上升沿时间
                uint16_t falling = HCSR04_GetFallingTime();  // 获取下降沿时间
                ultrasoundDistance = HCSR04_CalcDistance(rising, falling);  // 计算距离
                ultrasoundState = ULTRASOUND_IDLE;  // 切换回空闲状态
                ultrasoundDataValid = 1;  // 标记数据有效
            }
            break;

        default:  // 默认状态
            ultrasoundState = ULTRASOUND_IDLE;  // 恢复到空闲状态
            break;
    }
}

/**
  * @brief  获取当前测量距离
  * @param  无
  * @retval 距离值（单位：厘米）
  */
float Ultrasound_GetCurDistance(void) {
//    if (!Ultrasound_IsDataValid()) 
//        return -1.0f;

    return ultrasoundDistance;
}
/**
  * @brief  获取数据有效性标志
  * @param  无
  * @retval 1-数据有效, 0-数据无效
  */
uint8_t Ultrasound_IsDataValid(void) {
    return ultrasoundDataValid;  // 返回数据有效标志
}

/**
  * @brief  清除数据有效性标志
  * @param  无
  * @retval 无
  */
void Ultrasound_ClearDataValid(void) {
    ultrasoundDataValid = 0;  // 清除数据有效标志
}

/**
  * @brief  安全距离检查
  * @param  无
  * @retval 1-安全, 0-危险
  */
uint8_t SafetyDist_Check(void) {
    float distance = Ultrasound_GetCurDistance();  // 获取当前距离

    LOG_DEBUG("Distance:%6.2fcm", distance);  // 记录当前距离

    if (distance > 0.1f && distance < EMERGENCY_DISTANCE) {  // 检查是否在危险范围内
        return 0;  // 返回危险
    }

    return 1;  // 返回安全
}
