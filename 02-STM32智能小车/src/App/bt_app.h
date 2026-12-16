#ifndef __BT_APP_H
#define __BT_APP_H

#include "stm32f10x.h"

#define CAR_SPEED   Motor_PercentToRaw(carSpeedPercent)  // 小车速度（根据百分比换算）
#define BT_ACTION_TIMEOUT_MS 200  // 动作超时时间(ms)

void BT_Task(void);  // 蓝牙任务（接收指令+发送状态）

#endif
