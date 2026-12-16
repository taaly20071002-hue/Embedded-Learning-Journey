/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2025.9.1
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/

#include "delay.h"


/**
  * @brief  阻塞式微秒级延时
  * @param  us 延时时长
  * @retval 无
  */
void Delay_Nus(uint32_t us) 
{
    uint32_t ticks;
    uint32_t told, tnow, tcnt = 0;
    uint32_t reload = SysTick->LOAD;  // 获取重装载值，为了代码的严谨性，这里再读取一下重装载值

    ticks = us * (SYSTEM_CORE_CLOCK / 1000000);  // 计算延时所需的节拍数
    told = SysTick->VAL;  // 记录当前计数器的值

    while (1) {
        tnow = SysTick->VAL; // 读取当前计数器的值
        if (tnow != told) {
            if (tnow < told) {
                tcnt += told - tnow;  // 正常递减计数
            } else {
                tcnt += reload - tnow + told;  // 计数器溢出
            }
            told = tnow;
            if (tcnt >= ticks) break;  // 达到延时时间，退出循环
        }
    }
}
/**
  * @brief  阻塞式毫秒级延时
  * @param  ms 延时时长
  * @retval 无
  */
void Delay_Nms(uint32_t ms) {
    for (uint32_t i = 0; i < ms; i++) {
        Delay_Nus(1000);  // 调用微秒延时函数 1000 次，实现 1ms 延时
    }
}



