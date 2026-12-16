/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2026.5.5
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/

#include "log_usart.h"

/**
  * @brief  日志串口打印GPIO初始化
  * @param  无
  * @retval 无
  */    
static void USART1_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
	
    // 使能USART1，GPIOA时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    // USART1_TX   
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; // PA9
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // 复用推挽输出
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // USART1_RX   
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; // PA10
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
    GPIO_Init(GPIOA, &GPIO_InitStructure); 
}
/**
  * @brief  日志打印相关串口配置初始化
  * @param  bound 波特率
  * @retval 无
  */ 
static void USART1_Init(uint32_t bound) 
{
	USART_InitTypeDef USART_InitStructure;	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	
	// USART 初始化设置，找USART_Init
    USART_InitStructure.USART_BaudRate = bound; // 串口波特率
    USART_InitStructure.USART_WordLength = USART_WordLength_8b; // 字长为8位数据格式
    USART_InitStructure.USART_StopBits = USART_StopBits_1; // 一个停止位
    USART_InitStructure.USART_Parity = USART_Parity_No; // 无奇偶校验位
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件数据流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx; // 收发模式
    USART_Init(USART1, &USART_InitStructure); // 初始化串口1
	
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE); // 开启接收中断
    USART_Cmd(USART1, ENABLE); // 使能串口1
}
/**
  * @brief  日志串口接收中断初始化
  * @param  无
  * @retval 无
  */ 
static void USART1_NVIC_Init(void) 
{
	NVIC_InitTypeDef NVIC_InitStructure;

	// 设置2分组
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    // 设置中断源，当中断产生时会调用USART1_IRQn中断服务函数
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    // 设置抢占优先级
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
    // 设置子优先级
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    // 使能中断
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    // 初始化中断
    NVIC_Init(&NVIC_InitStructure);
}
/**
  * @brief  日志串口打印初始化
  * @param  bound 波特率
  * @retval 无
  */ 
void LOG_USART_Init(uint32_t bound)
{
    USART1_GPIO_Init();
    USART1_Init(bound);
    USART1_NVIC_Init();
}

/**
  * @brief  串口1中断服务函数
  * @param  无
  * @retval 无
  */ 
void USART1_IRQHandler(void) {
    if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        uint8_t data = USART_ReceiveData(USART1);
    }
}


/*重定义fputc函数，格式化打印*/
int fputc(int ch, FILE *f)
{      
    // 等待发送缓冲区为空
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);  
    // 发送字符    
    USART_SendData(USART1, (uint8_t)ch); //形参是int，所以要强制转换成8bit

	return ch;
}
  









