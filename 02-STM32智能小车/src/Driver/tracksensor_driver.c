/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2025.9.1
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/


/*****************************System头文件************************************/
/*****************************Driver头文件************************************/
#include "tracksensor_driver.h"


/**
  * @brief  循迹传感器驱动初始化
  * @param  无
  * @retval 无
  */
void TrackSensor_Driver_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;  // 定义GPIO初始化结构体
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB| RCC_APB2Periph_AFIO, ENABLE);  // 使能循迹传感器GPIO端口时钟
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE); // 禁用JTAG功能，启用SWD  
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 |GPIO_Pin_14 |GPIO_Pin_15|
                                  GPIO_Pin_1 | GPIO_Pin_3 |GPIO_Pin_4 |GPIO_Pin_5;  
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 设置为上拉输入模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 设置GPIO速度为50MHz

    GPIO_Init(GPIOB, &GPIO_InitStructure);  // 初始化GPIOB的指定引脚
}

