/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2026.5.5
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/

/*****************************System头文件************************************/
#include "delay.h"
#include "log_usart.h"
#include "oled.h"
/*****************************Driver头文件************************************/
#include "led_driver.h"
#include "motor_driver.h"
#include "bt_driver.h"
#include "servo_driver.h"
#include "hcsr04_driver.h"
#include "tracksensor_driver.h"
#include "battery_driver.h"
/*******************************App头文件*************************************/
#include "task_app.h"
#include "bt_driver.h"
#include "ultrasound_app.h"
#include "avoid_app.h"
#include "follow_app.h"
#include "track_app.h"
#include "bt_app.h"
#include "battery_app.h"


/**
  * @brief  系统初始化
  * @param  无
  * @retval 无
  */
static void System_Init(void)
{
    SysTick_Config(SYSTEM_CORE_CLOCK/1000); //初始化系统滴答定时器, 1ms进入一次滴答定时器中断
	LOG_USART_Init(115200);	 // 串口日志打印初始化
    OLED_Init(); // OLED显示初始化
}

/**
  * @brief  外设驱动初始化
  * @param  无
  * @retval 无
  */
static void Driver_Init(void)
{
    LED_Driver_Init();   // LED驱动初始化
    Motor_Driver_Init(); // 电机驱动初始化
    BT_Driver_Init(9600); // 蓝牙驱动初始化，默认9600波特率，如使用蓝牙无线串口推荐115200
    Servo_Driver_Init(); // 舵机驱动初始化
    HCSR04_Driver_Init(); // HC-SR04超声波驱动初始化
	TrackSensor_Driver_Init(); // 循迹传感器驱动初始化
    Battery_Driver_Init(); // 电池电压检测驱动初始化
}

/**
  * @brief  应用程序初始化
  * @param  无
  * @retval 无
  */
static void App_Init(void)
{
    // 任务初始化
    TaskApp_Init();
}


int main(void)
{
    System_Init();
    Driver_Init();
    App_Init();
    while(1)
    {
        // 调度器运行
        Scheduler_Run();
    }
}

