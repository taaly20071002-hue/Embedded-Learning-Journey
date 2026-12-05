#ifndef __SERIAL_H__
#define __SERIAL_H__
extern char Serial_TxPacket[];
extern uint8_t Serial_RxFlag;
extern char Serial_RxPacket[100];
void Serial_Init();
void Serial_SendByte(uint8_t Byte);
void Serial_SendString(uint8_t *String);
void Serial_SendArray(uint8_t *Array, uint16_t Length);
void Serial_SendNum(uint32_t Number,uint8_t Length);
void Serial_SendPacket()
uint8_t Serial_GetRxFlag();
#endif