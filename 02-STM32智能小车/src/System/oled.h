#ifndef __OLED_H
#define __OLED_H
#include "stm32f10x.h"
#include "stdio.h"
#include "stdarg.h"
#include "delay.h"


// GPIO引脚置高（释放总线）
#define SDA_HIGH  {GPIO_SetBits(GPIOB, GPIO_Pin_7), IIC_Delay();}
#define SCL_HIGH  {GPIO_SetBits(GPIOB, GPIO_Pin_6), IIC_Delay();}

// GPIO引脚置低（驱动总线）
#define SDA_LOW   {GPIO_ResetBits(GPIOB, GPIO_Pin_7), IIC_Delay();}
#define SCL_LOW   {GPIO_ResetBits(GPIOB, GPIO_Pin_6), IIC_Delay();}

// 读取SDA引脚状态（GPIO必须配置为开漏输出模式）
#define SDA_READ  GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_7)  


// 硬件定义
// OLED的I2C设备地址
#define OLED_ADDR       0x78
// OLED屏幕的横向像素数
#define OLED_WIDTH      128
// OLED屏幕的列向像素数
#define OLED_PAGES      8
// OLED屏幕的纵向像素数
#define OLED_HEIGHT     64
// 16x8字体的高度
#define FONT_SIZE_16    16
// 6x8字体的高度
#define FONT_SIZE_8     8



// 初始化I2C相关的GPIO引脚
void SOFT_I2C_GPIO_Config(void);
// 产生I2C起始信号
void Soft_I2C_Start(void);
// 产生I2C停止信号
void Soft_I2C_Stop(void);
// 向I2C总线发送一个字节的数据
void Soft_I2C_WriteByte(uint8_t data);
// 从I2C总线读取一个字节的数据
uint8_t Soft_I2C_ReadByte(void);
// 发送ACK应答信号
void Soft_I2C_SendACK(void);
// 发送NACK非应答信号
void Soft_I2C_SendNACK(void);
// 接收从设备的ACK应答信号
uint8_t Soft_I2C_ReceiveACK(void);
// 延时
void IIC_Delay(void);


// 初始化OLED屏幕
void OLED_Init(void);
// 向OLED发送一个字节的数据（可以是命令或数据）
void OLED_WriteByte(uint8_t addr, uint8_t data, uint8_t cmd);
// 向OLED发送一个命令
void OLED_WriteCmd(uint8_t cmd);
// 向OLED发送一个数据
void OLED_WriteData(uint8_t data);
// 设置OLED屏幕的显示位置
void OLED_SetPos(uint8_t x, uint8_t y);
// 读取OLED显存中的数据
uint8_t OLED_ReadData(void);
// 填充整个屏幕
void OLED_Fill(unsigned char fill_data);
// 清屏操作，将OLED屏幕的所有像素点置为熄灭状态
void OLED_Clear(void);
// 清除第几页中数据
void OLED_ClearPage(uint8_t page);
// 清除指定行位置的数据
void OLED_ClearByFont(uint8_t y, uint8_t font_size);
// 根据字体尺寸清除指定区域
void OLED_ClearAreaByFont(uint8_t x_start, uint8_t x_end, uint8_t y, uint8_t font_size);
// 在OLED屏幕上显示一个字符
void OLED_ShowChar(uint8_t x, uint8_t y, char chr, uint8_t size);
// 在OLED屏幕上显示一个字符串
void OLED_ShowString(uint8_t x, uint8_t y, const char* str, uint8_t size);
// 在OLED屏幕上显示一个数字
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size);
// 在OLED屏幕上显示一个中文字符
void OLED_ShowCN(unsigned char x, unsigned char y, unsigned char n);
// 在OLED屏幕上显示一幅图片
void OLED_ShowPicture(const uint8_t* bmp_data);
// 格式化输出字符串到OLED屏幕
void OLED_Printf(uint8_t x, uint8_t y, uint8_t size, const char* fmt, ...);
// 显示BMP位图
void OLED_DrawBMP(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char BMP[]);


#endif
