#ifndef __MYSPI_H__
#define __MYSPI_H__


void My_SPIinit();
void MySPI_Start();
void MySPI_Stop();
uint8_t MySPI_SwapByte(uint8_t ByteSend);

#endif