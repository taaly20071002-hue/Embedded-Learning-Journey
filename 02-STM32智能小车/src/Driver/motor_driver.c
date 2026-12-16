/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.1.0
* 程序日期：2026.3.17
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/


/*****************************System头文件************************************/
/*****************************Driver头文件************************************/
#include "motor_driver.h"


/**
  * @brief  电机驱动 GPIO 初始化
  * @param  无
  * @retval 无
  */
static void Motor_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;  // 定义GPIO配置结构体
	
    /* 使能相关时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |  // 使能GPIOA时钟
						   RCC_APB2Periph_GPIOB |  // 使能GPIOB时钟
                           RCC_APB2Periph_AFIO, ENABLE);  // 使能AFIO时钟

    /* 配置方向控制引脚 */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;  // 选择PA4、PA5引脚（左电机方向控制）
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;  // 设置为通用推挽输出模式
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;  // 设置输出速度为50MHz
    GPIO_Init(GPIOA, &GPIO_InitStruct);  // 初始化GPIOA的PA4、PA5引脚

    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_11;  // 选择PA8、PA11引脚（右电机方向控制）
    GPIO_Init(GPIOA, &GPIO_InitStruct);  // 初始化GPIOA的PA8、PA11引脚

    /* 配置PWM输出引脚 */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8|GPIO_Pin_9;  // 选择PB8、PB9引脚（电机PWM输出）
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;  // 设置为复用推挽输出模式
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;  // 设置输出速度为50MHz
    GPIO_Init(GPIOB, &GPIO_InitStruct);  // 初始化GPIOB的PB8、PB9引脚
}

/**
  * @brief  电机驱动 PWM 初始化
  * @param  无
  * @retval 无
  */
static void Motor_PWM_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_BaseStruct;  // 定义定时器时间基准配置结构体
    TIM_OCInitTypeDef TIM_OCStruct;  // 定义定时器输出比较配置结构体
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);  // 使能TIM4时钟（位于APB1总线）
	
	/* 定时器基本配置 */
    TIM_BaseStruct.TIM_Period = MOTOR_PWM_PERIOD - 1;  // 设置自动重装载值
    TIM_BaseStruct.TIM_Prescaler = MOTOR_PWM_PRESCALER - 1;  // 设置预分频系数
    TIM_BaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;  // 时钟不分频
    TIM_BaseStruct.TIM_CounterMode = TIM_CounterMode_Up;  // 向上计数模式

    TIM_TimeBaseInit(TIM4, &TIM_BaseStruct);  // 初始化TIM4定时器

    /* PWM输出比较配置 */
    TIM_OCStruct.TIM_OCMode = TIM_OCMode_PWM1;  // PWM模式1（CNT<CCR时输出有效电平）
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;  // 使能输出
    TIM_OCStruct.TIM_Pulse = 0;  // 初始脉冲宽度为0
    TIM_OCStruct.TIM_OCPolarity = TIM_OCPolarity_High;  // 高电平有效

    // 左电机PWM通道
    TIM_OC3Init(TIM4, &TIM_OCStruct);  // 初始化TIM4通道3
    TIM_OC3PreloadConfig(TIM4, TIM_OCPreload_Enable);  // 使能通道3预装载

    // 右电机PWM通道
    TIM_OC4Init(TIM4, &TIM_OCStruct);  // 初始化TIM4通道4
    TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);  // 使能通道4预装载

    TIM_Cmd(TIM4, ENABLE);  // 使能TIM4定时器
}

/**
  * @brief  电机驱动初始化
  * @param  无
  * @retval 无
  */
void Motor_Driver_Init(void)
{
    Motor_GPIO_Init();  // 初始化GPIO
    Motor_PWM_Init();   // 初始化PWM
}

/**
  * @brief  将百分比转速转换为原始PWM值
  * @param  percent: 百分比转速 (0~100)
  * @retval 原始PWM值 (0~MOTOR_PWM_MAX_VALUE)
  */
uint16_t Motor_PercentToRaw(uint8_t percent)
{
    uint32_t rawSpeed;  // 存储计算后的原始PWM值
    
    /* 边界处理 */
    if (percent > 100) {  // 如果百分比超过100
        percent = 100;  // 限制为100
    }
    
    /* 计算转换值：percent/100 * MOTOR_PWM_MAX_VALUE */
    rawSpeed = (uint32_t)percent * MOTOR_PWM_MAX_VALUE / 100;  // 计算原始PWM值
    
    /* 确保不超过最大值 */
    if (rawSpeed > MOTOR_PWM_MAX_VALUE) {  // 如果超过最大值
        rawSpeed = MOTOR_PWM_MAX_VALUE;  // 限制为最大值
    }
    
    return (uint16_t)rawSpeed;  // 返回原始PWM值
}


/**
  * @brief  左电机PWM控制
  * @param  AIN1    左电机控制1状态(MOTOR_ON/MOTOR_OFF)
  * @param  AIN2    左电机控制2状态(MOTOR_ON/MOTOR_OFF)
  * @param  pwm     PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @note   真值表如下:
  *         AIN1 | AIN2 | 电机状态
  *         -----|------|-------------
  *         0    | 0    | 停止(刹车)
  *         0    | 1    | 反转(向后转)
  *         1    | 0    | 正转(向前转)
  *         1    | 1    | 刹车(立即停止)
  */
static void Motor_Left_Ctrl(uint8_t AIN1, uint8_t AIN2, uint16_t pwm)
{
    /* 边界处理 */
    if (pwm > MOTOR_PWM_MAX_VALUE) {  // 如果PWM值超过最大值
        pwm = MOTOR_PWM_MAX_VALUE;  // 限制为最大值
    }
    
    GPIO_WriteBit(GPIOA, GPIO_Pin_4, (AIN1) ? Bit_SET : Bit_RESET);  // 设置AIN1引脚状态
    GPIO_WriteBit(GPIOA, GPIO_Pin_5, (AIN2) ? Bit_SET : Bit_RESET);  // 设置AIN2引脚状态
    TIM_SetCompare3(TIM4, pwm);  // 设置左电机PWM值
}

/**
  * @brief  右电机PWM控制
  * @param  BIN1    右电机控制1状态(MOTOR_ON/MOTOR_OFF)
  * @param  BIN2    右电机控制2状态(MOTOR_ON/MOTOR_OFF)
  * @param  pwm     PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @note   真值表如下:
  *         BIN1 | BIN2 | 电机状态
  *         -----|------|-------------
  *         0    | 0    | 停止(刹车)
  *         0    | 1    | 反转(向后转)
  *         1    | 0    | 正转(向前转)
  *         1    | 1    | 刹车(立即停止)
  */
static void Motor_Right_Ctrl(uint8_t BIN1, uint8_t BIN2, uint16_t pwm)
{
    /* 边界处理 */
    if (pwm > MOTOR_PWM_MAX_VALUE) {  // 如果PWM值超过最大值
        pwm = MOTOR_PWM_MAX_VALUE;  // 限制为最大值
    }
    
    GPIO_WriteBit(GPIOA, GPIO_Pin_8, (BIN1) ? Bit_SET : Bit_RESET);  // 设置BIN1引脚状态
    GPIO_WriteBit(GPIOA, GPIO_Pin_11, (BIN2) ? Bit_SET : Bit_RESET);  // 设置BIN2引脚状态
    TIM_SetCompare4(TIM4, pwm);  // 设置右电机PWM值
}

/**
  * @brief  前进驱动
  * @param  pwmSpeed: PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @retval 无
  */
void Car_Forward(uint16_t pwmSpeed)
{
    Motor_Left_Ctrl(MOTOR_ON, MOTOR_OFF, pwmSpeed);  // 左电机正转
    Motor_Right_Ctrl(MOTOR_ON, MOTOR_OFF, pwmSpeed);  // 右电机正转
}


/**
  * @brief  后退驱动
  * @param  pwmSpeed: PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @retval 无
  */
void Car_Backward(uint16_t pwmSpeed)
{
    Motor_Left_Ctrl(MOTOR_OFF, MOTOR_ON, pwmSpeed);  // 左电机反转
    Motor_Right_Ctrl(MOTOR_OFF, MOTOR_ON, pwmSpeed);  // 右电机反转
}

/**
  * @brief  原地左转
  * @param  pwmSpeed: PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @retval 无
  */
void Car_SpinLeft(uint16_t pwmSpeed)
{
    Motor_Left_Ctrl(MOTOR_OFF, MOTOR_ON, pwmSpeed);  // 左电机反转
    Motor_Right_Ctrl(MOTOR_ON, MOTOR_OFF, pwmSpeed);  // 右电机正转
}

/**
  * @brief  原地右转
  * @param  pwmSpeed: PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @retval 无
  */
void Car_SpinRight(uint16_t pwmSpeed)
{
    Motor_Left_Ctrl(MOTOR_ON, MOTOR_OFF, pwmSpeed);  // 左电机正转
    Motor_Right_Ctrl(MOTOR_OFF, MOTOR_ON, pwmSpeed);  // 右电机反转
}

/**
  * @brief  差速左转弯，与视频有差异，建议自行设置左右电机速度
  * @param  leftSpeed: 左轮PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @param  rightSpeed: 右轮PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @retval 无
  */
void Car_TurnLeft(uint16_t leftSpeed, uint16_t rightSpeed)
{
    Motor_Left_Ctrl(MOTOR_ON, MOTOR_OFF, leftSpeed);  // 左电机正转
    Motor_Right_Ctrl(MOTOR_ON, MOTOR_OFF, rightSpeed);  // 右电机正转
}

/**
  * @brief  差速右转弯，与视频有差异，建议自行设置左右电机速度
  * @param  leftSpeed: 左轮PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @param  rightSpeed: 右轮PWM原始值(0~MOTOR_PWM_MAX_VALUE)
  * @retval 无
  */
void Car_TurnRight(uint16_t leftSpeed, uint16_t rightSpeed)
{
    Motor_Left_Ctrl(MOTOR_ON, MOTOR_OFF, leftSpeed);  // 左电机正转
    Motor_Right_Ctrl(MOTOR_ON, MOTOR_OFF, rightSpeed);  // 右电机正转
}

/**
  * @brief  设置电机速度（差速控制）
  * @param  leftSpeed: 左轮PWM原始值(0~MOTOR_PWM_MAX_VALUE)，正数为正转，负数为反转
  * @param  rightSpeed: 右轮PWM原始值(0~MOTOR_PWM_MAX_VALUE)，正数为正转，负数为反转
  * @retval 无
  */
void Car_SetSpeed(int16_t leftSpeed, int16_t rightSpeed)
{
    uint16_t left_pwm, right_pwm;
    
    // 处理左电机
    if (leftSpeed >= 0) {
        // 正转
        Motor_Left_Ctrl(MOTOR_ON, MOTOR_OFF, (uint16_t)leftSpeed);
    } else {
        // 反转，取绝对值
        left_pwm = (uint16_t)(-leftSpeed);
        Motor_Left_Ctrl(MOTOR_OFF, MOTOR_ON, left_pwm);
    }
    
    // 处理右电机
    if (rightSpeed >= 0) {
        // 正转
        Motor_Right_Ctrl(MOTOR_ON, MOTOR_OFF, (uint16_t)rightSpeed);
    } else {
        // 反转，取绝对值
        right_pwm = (uint16_t)(-rightSpeed);
        Motor_Right_Ctrl(MOTOR_OFF, MOTOR_ON, right_pwm);
    }
}

/**
  * @brief  停止驱动
  * @param  无
  * @retval 无
  */
void Car_Stop(void)
{
    Motor_Left_Ctrl(MOTOR_OFF, MOTOR_OFF, 0);  // 左电机停止
    Motor_Right_Ctrl(MOTOR_OFF, MOTOR_OFF, 0);  // 右电机停止
}

