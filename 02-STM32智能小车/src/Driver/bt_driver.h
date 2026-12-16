#ifndef __BT_DRIVER_H
#define __BT_DRIVER_H

#include "stm32f10x.h"



void BT_Driver_Init(uint32_t bound); // HC-05蓝牙模块驱动初始化
uint8_t BT_ReceiveData(uint8_t* pData); // 从HC-05蓝牙模块读取数据
void BT_SendByte(uint8_t byte); // 发送单个字节数据到HC-05蓝牙模块
void BT_SendBuffer(uint8_t *pData, uint16_t length); // 发送数据数组到HC-05蓝牙模块
void BT_SendString(char* str); // 发送字符串到HC-05蓝牙模块
int BT_Printf(const char* format, ...); // 发送格式化的数据到HC-05蓝牙模块

#endif

