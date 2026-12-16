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
#include "servo_driver.h"


/**
  * @brief  舵机 GPIO 初始化
  * @param  无
  * @retval 无
  */
static void Servo_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;  // 定义GPIO初始化结构体
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);  // 使能GPIOA时钟
	
	// 配置PA1为复用推挽模式（用于TIM2通道2输出PWM）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;  // 选择PA1引脚
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  // 设置为复用推挽输出模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 设置输出速度为50MHz
    GPIO_Init(GPIOA, &GPIO_InitStructure);  // 初始化GPIOA的PA1引脚
}

/**
  * @brief  舵机 PWM 初始化
  * @param  无
  * @retval 无
  */
static void Servo_PWM_Init(void) {
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;  // 定义定时器时间基准初始化结构体
    TIM_OCInitTypeDef TIM_OCInitStructure;  // 定义定时器输出比较初始化结构体

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);  // 使能TIM2时钟

    // 设置TIM2时间基准为20ms周期（舵机标准PWM周期）
    TIM_TimeBaseStructure.TIM_Period = 20000-1;  // ARR值为19999，分频后周期为20ms
    TIM_TimeBaseStructure.TIM_Prescaler = 72-1;  // 预分频系数为71，72MHz/72=1MHz（1us/计数）
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;  // 时钟不分频
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  // 向上计数模式
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);  // 初始化TIM2时间基准

    // 设置PWM模式为通道2输出
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;  // PWM模式1（CNT<CCR时输出有效电平）
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;  // 使能输出
    TIM_OCInitStructure.TIM_Pulse = CENTER_PULSE;  // 初始脉冲宽度为1.5ms（对应舵机中位）
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;  // 高电平有效
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);  // 初始化TIM2通道2

    // 使能TIM2
    TIM_Cmd(TIM2, ENABLE);  // 使能TIM2定时器
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);  // 开启通道2预装载寄存器
}

/**
  * @brief  舵机驱动初始化
  * @param  无
  * @retval 无
  */
void Servo_Driver_Init(void)
{
    Servo_GPIO_Init();  // 初始化GPIO
    Servo_PWM_Init();   // 初始化PWM
}

/**
  * @brief  设置水平舵机角度
  * @param  angle: 目标角度(-90°~ 90°)
  * @retval 无
  * @note   小车正前方为0°, 左为负角度, 右为正角度
  */
void Set_HorizServoAngle(int8_t angle) {
    uint16_t pulse_width;  // 存储计算后的脉冲宽度
    
    // 角度转换为脉宽，单位为us
    /*公式：Pulse = 1500 - (angle * 1000) / 90
	  其中1500为中心点，理论上居中，但实际中可能需要微调*/
    pulse_width = CENTER_PULSE - (angle * PULSE_RANGE) / 90;  // 根据角度计算脉冲宽度
    
    TIM_SetCompare2(TIM2, pulse_width);  // 设置TIM2通道2的比较值（即脉冲宽度）
}

