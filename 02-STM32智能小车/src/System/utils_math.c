/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2025.9.1
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/

#include "utils_math.h"

/*****************相关数学功能函数********************/

/**
  * @brief  极简冒泡排序函数
  * @param  无
  * @retval 无
  */  
void BubbleSort(float arr[], int n) 
{
    for (int i = 0; i < n-1; i++) 
    {
        if (arr[i] > arr[i+1]) 
        {
            float temp = arr[i];
            arr[i] = arr[i+1];
            arr[i+1] = temp;
        }
    }
}
/**
  * @brief  取绝对值函数
  * @param  输入值
  * @retval 取绝对值后的值
  */  
int Abs(int num) {
    return (num < 0) ? -num : num;
}

/**
  * @brief  限幅函数（整型）
  * @param  value : 输入值
  * @param  min_val : 最小值
  * @param  max_val : 最大值
  * @retval 限制后的值
  */
int Constrain_Int(int value, int min_val, int max_val) 
{
    // 安全检查：确保min <= max
    if(min_val > max_val) {
        int32_t temp = min_val;
        min_val = max_val;
        max_val = temp;
    }
    
    if(value < min_val) {
        return min_val;
    } else if(value > max_val) {
        return max_val;
    } else {
        return value;
    }
}

/**
  * @brief  计算数据的求和校验值
  * @param  data 数据指针
  * @param  len 数据长度
  * @retval 8位求和校验值
  */
uint8_t SumCheck(const uint8_t* data, uint16_t len) 
{
    uint16_t sum = 0;  // 使用16位变量防止溢出
    
    for (uint16_t i = 0; i < len; i++)
    {
        sum += *data++;
    }
    
    // 返回和的低8位
    return (uint8_t)sum;
}

