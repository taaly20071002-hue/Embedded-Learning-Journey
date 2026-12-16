#ifndef __UTILS_MATH_H
#define __UTILS_MATH_H 			   

#include "stm32f10x.h"
#include "stdio.h" 
#include "math.h" 

#define M_PI 3.14


void BubbleSort(float arr[], int n); // 极简冒泡排序函数
int Abs(int num); // 取绝对值函数
int Constrain_Int(int value, int min_val, int max_val); // 限幅函数（整型）
uint8_t SumCheck(const uint8_t* data, uint16_t len); // 计算数据的求和校验值

#endif

