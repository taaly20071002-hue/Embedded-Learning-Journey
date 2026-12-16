/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2025.9.1
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/


/*****************************System头文件************************************/
#include "delay.h"
/*****************************Driver头文件************************************/
#include "battery_driver.h"

/**
  * @brief  电池电压检测引脚初始化
  * @param  无
  * @retval 无
  */
static void Battery_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;  // 定义GPIO初始化结构体
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);  // 使能GPIOB时钟
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;  // 选择PB0引脚
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 设置输出速度为50MHz
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;  // 设置为模拟输入模式
    
    GPIO_Init(GPIOB, &GPIO_InitStructure);  // 初始化GPIOB的PB0引脚
}


/**
  * @brief  电池电压检测ADC初始化
  * @param  无
  * @retval 无
  */
static void Battery_ADC_Init(void)
{
    ADC_InitTypeDef ADC_InitStructure;  // 定义ADC初始化结构体
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);  // 使能ADC1时钟
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);   // 设置ADC分频因子6，72M/6=12MHz（ADC最大不能超过14MHz）
    
    // 配置ADC基础参数
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;  // 设置为独立模式
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;       // 禁用多通道扫描模式
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE; // 禁用连续转换模式（单次转换）
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; // 软件触发转换
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right; // 数据右对齐
    ADC_InitStructure.ADC_NbrOfChannel = 1;             // 配置1个转换通道
    ADC_Init(ADC1, &ADC_InitStructure);  // 初始化ADC1

    // 配置通道8的转换顺序和采样时间
    ADC_RegularChannelConfig(ADC1, ADC_Channel_8, 1, ADC_SampleTime_239Cycles5);
    
    // 使能ADC并校准
    ADC_Cmd(ADC1, ENABLE);  // 使能ADC1
    
    // 执行ADC校准（需先使能）
    ADC_ResetCalibration(ADC1);  // 复位校准寄存器
    while(ADC_GetResetCalibrationStatus(ADC1));  // 等待复位校准完成
    ADC_StartCalibration(ADC1);  // 开始ADC校准
    while(ADC_GetCalibrationStatus(ADC1));  // 等待校准完成
}

/**
  * @brief  电池电压检测驱动初始化
  * @param  无
  * @retval 无
  */
void Battery_Driver_Init(void)
{
    Battery_GPIO_Init();  // 初始化GPIO引脚
    Battery_ADC_Init();   // 初始化ADC
}

/**
  * @brief  采集电池电压（单位：伏特）
  * @param  无
  * @retval 实际电池电压
  */
float Acq_BatteryVoltage(void)
{
    uint32_t adcSum = 0;  // 用于累加ADC采样值的变量
    
    // 多次采样求平均值，提高精度
    for(int i = 0; i < ADC_SAMPLE_TIMES; i++)
    {
        ADC_SoftwareStartConvCmd(ADC1, ENABLE);          // 启动软件触发转换
        while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));    // 等待转换完成（EOC标志置位）
        adcSum += ADC_GetConversionValue(ADC1);          // 累加本次采样值
        ADC_ClearFlag(ADC1, ADC_FLAG_EOC);                // 清除转换完成标志
    }
    
    // 计算平均值
    float adcAvg = (float)adcSum / ADC_SAMPLE_TIMES;
    
    /* 电压计算说明:
     * 1. ADC值转换为输入引脚电压: Vadc = (adc_avg / 4095) * Vref 
     * 2. 根据分压比计算电池电压:
     *    实际分压比 = R2 / ( R1 + R2) = 100K / 400K = 1/4 = 0.25
     * 3. 电池电压 = Vadc / 0.25 = Vadc * 4
     */
    const float DIVIDER_RATIO = 4;    // 分压系数
    const float VREF = 3.3f;          // STM32参考电压
    
    float Voltage = (adcAvg / 4095.0f) * VREF;  // 计算ADC输入引脚的实际电压
    float batVoltage = Voltage * DIVIDER_RATIO;  // 根据分压比计算实际电池电压
    
    return batVoltage;  // 返回电池电压值
}

