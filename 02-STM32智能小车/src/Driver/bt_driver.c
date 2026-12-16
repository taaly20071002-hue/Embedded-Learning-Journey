/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2025.9.1
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/


/*****************************System头文件************************************/
#include "log_usart.h"	 
#include <stdarg.h>
/*****************************Driver头文件************************************/
#include "bt_driver.h"


static uint8_t btData;  // 存储接收到的蓝牙数据
static uint8_t btDataValid;  // 蓝牙数据有效标志

/**
  * @brief  蓝牙模块 GPIO 初始化
  * @param  无
  * @retval 无
  */
static void BT_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;  // 定义GPIO初始化结构体
	
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);  // 使能GPIOA时钟

    // USART2_TX 配置PA2为复用推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;  // 选择PA2引脚
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 设置输出速度为50MHz
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;  // 设置为复用推挽输出模式
    GPIO_Init(GPIOA, &GPIO_InitStructure);  // 初始化GPIOA的PA2引脚

    // USART2_RX 配置PA3为浮空输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;  // 选择PA3引脚
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;  // 设置为浮空输入模式
    GPIO_Init(GPIOA, &GPIO_InitStructure);  // 初始化GPIOA的PA3引脚
}

/**
  * @brief  蓝牙模块串口初始化
  * @param  bound: 波特率
  * @retval 无
  */
static void BT_USART_Init(uint32_t bound)
{
  USART_InitTypeDef USART_InitStructure;  // 定义串口初始化结构体	
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);  // 使能USART2时钟
	
	// USART 初始化设置
    USART_InitStructure.USART_BaudRate = bound;  // 设置波特率
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;  // 设置字长为8位
    USART_InitStructure.USART_StopBits = USART_StopBits_1;  // 设置1个停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;  // 无奇偶校验
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;  // 无硬件流控
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;  // 使能收发模式
    USART_Init(USART2, &USART_InitStructure);  // 初始化USART2串口
	
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);  // 开启接收中断
    USART_Cmd(USART2, ENABLE);  // 使能USART2串口
}

/**
  * @brief  蓝牙模块串口中断初始化
  * @param  无
  * @retval 无
  */
static void BT_NVIC_Init(void) 
{
	NVIC_InitTypeDef NVIC_InitStructure;  // 定义NVIC初始化结构体

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);  // 设置中断优先级分组为2
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;  // 设置中断通道为USART2
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;  // 设置抢占优先级为1
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;  // 设置子优先级为0
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;  // 使能该中断通道

    NVIC_Init(&NVIC_InitStructure);  // 初始化NVIC
}

/**
  * @brief  蓝牙模块驱动初始化
  * @param  bound: 波特率
  * @retval 无
  */
void BT_Driver_Init(uint32_t bound)
{
    BT_GPIO_Init();  // 初始化GPIO
    BT_USART_Init(bound);  // 初始化串口
    BT_NVIC_Init();  // 初始化中断
}

/**
  * @brief  串口2中断服务函数
  * @param  无
  * @retval 无
  */
void USART2_IRQHandler(void) {
    // 判断USART2的接收中断是否发生
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET) {
		btData = USART_ReceiveData(USART2);  // 从寄存器中读取接收到的字节
        LOG_DEBUG("HC-05 recvice = 0x%02X", btData);  // 记录接收到的数据
        btDataValid = 1;  // 设置数据有效标志
    }
}

/**
  * @brief  从蓝牙模块读取数据
  * @param  pData: 指向存储接收到数据的指针
  * @retval 1: 成功读取数据
  *         0: 无新数据
  */
uint8_t BT_ReceiveData(uint8_t* pData) 
{
    if(btDataValid) {  // 检查是否有新数据
        if(pData) *pData = btData;  // 如果提供了指针，将数据写入
        btDataValid = 0;  // 清除数据有效标志
        return 1;  // 返回成功
    }
    return 0;  // 返回无数据
}

/**
  * @brief  发送单字节数据到蓝牙模块
  * @param  byte: 要发送的单字节
  * @retval 无
  */
void BT_SendByte(uint8_t byte)
{
    USART_SendData(USART2, byte);  // 通过USART2发送字节
    while(USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);  // 等待发送完成
}

/**
  * @brief  发送缓冲区数据到蓝牙模块
  * @param  pData: 指向要发送的数据缓冲区的指针
  * @param  length: 要发送的数据长度
  * @retval 无
  */
void BT_SendBuffer(uint8_t *pData, uint16_t length)
{
    if(pData == NULL || length == 0) return;  // 参数校验，无效则返回
    
    for(uint16_t i = 0; i < length; i++)  // 遍历缓冲区
    {
        BT_SendByte(pData[i]);  // 逐字节发送
    }
}

/**
  * @brief  发送字符串到蓝牙模块
  * @param  str: 要发送的以'\0'结尾的字符串
  * @retval 无
  */
void BT_SendString(char* str)
{
    while(*str) {  // 遍历字符串直到遇到结束符
        BT_SendByte(*str++);  // 逐字符发送
    }
}

/**
  * @brief  发送格式化数据到蓝牙模块
  * @param  format: 格式控制字符串，类似printf
  * @param  ...: 可变参数
  * @retval 实际发送的字节数
  */
int BT_Printf(const char* format, ...)
{
    char buffer[128];  // 定义格式化输出缓冲区
    va_list args;  // 定义可变参数列表
    int length;  // 存储格式化后的字符串长度
    
    va_start(args, format);  // 初始化可变参数列表
    length = vsnprintf(buffer, sizeof(buffer), format, args);  // 格式化字符串到缓冲区
    va_end(args);  // 结束可变参数处理
    
    if(length > 0) {  // 如果格式化成功
        for(int i = 0; i < length; i++) {  // 遍历格式化后的字符串
            BT_SendByte(buffer[i]);  // 逐字节发送
        }
        return length;  // 返回发送的字节数
    }
    return 0;  // 返回0表示发送失败
}

