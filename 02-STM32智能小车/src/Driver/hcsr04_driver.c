/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2025.9.1
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/


/*****************************System头文件************************************/
#include "utils_math.h"  
#include "oled.h"        
#include "delay.h"      
#include "log_usart.h"   
/*****************************Driver头文件************************************/
#include "hcsr04_driver.h"  
/*******************************App头文件*************************************/

static uint16_t capture1Value = 0;  // 通道1捕获值（上升沿时间）
static uint16_t capture2Value = 0;  // 通道2捕获值（下降沿时间）
static uint8_t risingEdgeCaptured = 0;  // 上升沿捕获标志

/**
  * @brief  超声波模块相关 GPIO 初始化
  * @param  无
  * @retval 无
  */
static void HCSR04_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;  // 定义GPIO初始化结构体

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);  // 使能GPIOA和AFIO时钟

    // 配置Trig PA7引脚为推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;  // 选择PA7引脚（Trigger引脚）
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;  // 设置为推挽输出模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 设置输出速度为50MHz
    GPIO_Init(GPIOA, &GPIO_InitStructure);  // 初始化GPIOA的PA7引脚

    // 配置Echo PA6引脚为复用功能输入（用于TIM3通道1输入捕获）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;  // 选择PA6引脚（Echo引脚）
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;  // 浮空输入模式
    GPIO_Init(GPIOA, &GPIO_InitStructure);  // 初始化GPIOA的PA6引脚
}
/**
  * @brief  超声波模块定时器初始化（输入捕获模式）
  * @param  无
  * @retval 无
  */
static void HCSR04_TIM_Init(void)
{
   TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;  // 定义定时器时间基准初始化结构体
    TIM_ICInitTypeDef TIM_ICInitStructure;  // 定义定时器输入捕获初始化结构体

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);  // 使能TIM3时钟（APB1总线）

    // 定时器基本配置
    TIM_TimeBaseStructure.TIM_Period = 0xFFFF - 1;  // 设置自动重装载值为65535
    TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;  // 设置预分频系数为71（72MHz/72=1MHz，即1us计数一次）
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;  // 设置时钟分割为不分频
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  // 设置计数模式为向上计数
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);  // 初始化TIM3定时器

    // 通道1配置为上升沿捕获
    TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;  // 选择通道1
    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising;  // 设置为上升沿捕获
    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI;  // 设置为直接映射（通道1对应TI1）
    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;  // 设置输入捕获不分频
    TIM_ICInitStructure.TIM_ICFilter = 0x0;  // 设置输入捕获滤波为0（不滤波）
    TIM_ICInit(TIM3, &TIM_ICInitStructure);  // 初始化TIM3通道1输入捕获

    // 通道2配置为下降沿捕获
    TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;  // 选择通道2
    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Falling;  // 设置为下降沿捕获
    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_IndirectTI;  // 设置为间接映射（通道2对应TI1）
    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;  // 设置输入捕获不分频
    TIM_ICInitStructure.TIM_ICFilter = 0x0;  // 设置输入捕获滤波为0（不滤波）
    TIM_ICInit(TIM3, &TIM_ICInitStructure);  // 初始化TIM3通道2输入捕获

    TIM_ITConfig(TIM3, TIM_IT_CC1 | TIM_IT_CC2, ENABLE);  // 使能通道1和通道2的捕获比较中断
    TIM_Cmd(TIM3, ENABLE);  // 使能TIM3定时器
}

/**
  * @brief  超声波模块中断初始化
  * @param  无
  * @retval 无
  */
static void HCSR04_NVIC_Init(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;  // 定义NVIC初始化结构体
    
    // 配置TIM3中断
    NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;  // 设置中断通道为TIM3中断
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;  // 设置抢占优先级为1
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;  // 设置子优先级为0
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  // 使能该中断通道
    NVIC_Init(&NVIC_InitStructure);  // 初始化NVIC
}


/**
  * @brief  定时器TIM3输入捕获中断服务函数
  * @param  无
  * @retval 无
  */
void TIM3_IRQHandler(void) {
    if (TIM_GetITStatus(TIM3, TIM_IT_CC1) != RESET) {  // 检查TIM3通道1捕获比较中断标志
        TIM_ClearITPendingBit(TIM3, TIM_IT_CC1);  // 清除TIM3通道1捕获比较中断标志
        capture1Value = TIM_GetCapture1(TIM3);  // 读取通道1捕获值（上升沿时间）
    }

    if (TIM_GetITStatus(TIM3, TIM_IT_CC2) != RESET) {  // 检查TIM3通道2捕获比较中断标志
        TIM_ClearITPendingBit(TIM3, TIM_IT_CC2);  // 清除TIM3通道2捕获比较中断标志
        capture2Value = TIM_GetCapture2(TIM3);  // 读取通道2捕获值（下降沿时间）
        risingEdgeCaptured = 1;  // 设置上升沿捕获标志
    }
}

/**
  * @brief  超声波模块驱动初始化
  * @param  无
  * @retval 无
  */
void HCSR04_Driver_Init(void)
{
    HCSR04_GPIO_Init();  // 初始化GPIO
    HCSR04_TIM_Init();  // 初始化定时器
    HCSR04_NVIC_Init();  // 初始化中断
}

/**
  * @brief  发送触发信号
  * @param  无
  * @retval 无
  */
void HCSR04_Trigger(void)
{
    GPIO_SetBits(GPIOA, GPIO_Pin_7);  // PA7引脚输出高电平（触发信号开始）
    Delay_Nus(10);  // 延时10us
    GPIO_ResetBits(GPIOA, GPIO_Pin_7);  // PA7引脚输出低电平（触发信号结束）

    risingEdgeCaptured = 0;  // 清除上升沿捕获标志
    capture1Value = 0;  // 清除通道1捕获值
    capture2Value = 0;  // 清除通道2捕获值

    TIM_SetCounter(TIM3, 0);  // 清零定时器计数器
}

/**
  * @brief  获取上升沿捕获标志
  * @param  无
  * @retval 上升沿捕获标志
  */
uint8_t HCSR04_GetRisingEdgeFlag(void)
{
    return risingEdgeCaptured;  // 返回上升沿捕获标志
}

/**
  * @brief  获取上升沿捕获值
  * @param  无
  * @retval 通道1捕获值
  */
uint16_t HCSR04_GetRisingTime(void)
{
    return capture1Value;  // 返回通道1捕获值（上升沿时间）
}

/**
  * @brief  获取下降沿捕获值
  * @param  无
  * @retval 通道2捕获值
  */
uint16_t HCSR04_GetFallingTime(void)
{
    return capture2Value;  // 返回通道2捕获值（下降沿时间）
}

/**
  * @brief  计算距离
  * @param  rising: 上升沿时间
  * @param  falling: 下降沿时间
  * @retval 距离值（单位：厘米）
  */
float HCSR04_CalcDistance(uint16_t rising, uint16_t falling)
{
    uint16_t pulse_width = falling - rising;  // 计算脉冲宽度（高电平持续时间）
    return (float)pulse_width * 0.034f / 2.0f;  // 计算距离：脉宽(us) * 声速(0.034cm/us) / 2（往返）
}

/**
  * @brief  获取当前定时器计数值
  * @param  无
  * @retval 定时器计数值
  */
uint16_t HCSR04_GetCounter(void)
{
    return TIM_GetCounter(TIM3);  // 返回TIM3当前计数值
}

