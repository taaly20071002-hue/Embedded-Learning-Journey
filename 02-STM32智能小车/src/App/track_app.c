/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.1.0
* 程序日期：2026.5.28
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/


/*****************************System头文件************************************/
#include "log_usart.h"
#include "oled.h"
/*****************************Driver头文件************************************/
#include "tracksensor_driver.h"
#include "motor_driver.h"
#include "bt_driver.h"
/*******************************App头文件*************************************/
#include "track_app.h"
#include "ultrasound_app.h"
#include "task_scheduler.h"



// 全局变量
#if ENABLE_COUNTDOWN_START
static CarState_e carState = STATE_COUNTDOWN;     // 初始状态：倒计时启动
#else
static CarState_e carState = STATE_NORMAL_TRACKING; // 初始状态：正常循迹
#endif

static uint8_t lostLineCount = 0;  // 丢失线路计数

// 传感器数据转二进制字符串辅助函数
#ifdef TRACK_SENSOR_NUM_4
const char* Track_SensorToBinary(uint8_t sensors) {
    static char str[5] = "0000";
    for (int i = 0; i < 4; i++) {
        str[3-i] = (sensors & (1 << i)) ? '1' : '0';
    }
    return str;
}
#elif defined(TRACK_SENSOR_NUM_8)
const char* Track_SensorToBinary(uint8_t sensors) {
    static char str[9] = "00000000";
    for (int i = 0; i < 8; i++) {
        str[7-i] = (sensors & (1 << i)) ? '1' : '0';
    }
    return str;
}
#endif

// 获取当前传感器值
uint8_t Track_GetSensors(void) {
    #ifdef TRACK_SENSOR_NUM_4
    return ReadSensors_4Way();
    #elif defined(TRACK_SENSOR_NUM_8)
    return ReadSensors_8Way();
    #endif
}

#ifdef TRACK_SENSOR_NUM_4
// ============================================
// 4路循迹传感器代码
// ============================================

/*
传感器检测到黑线，亮灯

传感器逻辑说明：0b1111表示四个传感器都检测到黑线

逻辑规则：1=检测到,0=未检测到

计算方法：计算为1的位数表示偏离黑线的方向和程度
*/
static uint8_t lastDetectedSide = 0;  // 最后检测到黑线的一侧：0=左侧, 1=右侧

// 强转预检测状态变量
static uint8_t strongTurnCheckCount = 0;  // 强转预检测阶段计数器
#define STRONG_TURN_CHECK_MAX 20  // 预检测最大次数

/**
  * @brief  读取传感器状态并返回编码值
  * @param  无
  * @retval 传感器状态编码
  */
uint8_t ReadSensors_4Way(void) {
    uint8_t sensors = 0;

    // 位映射：bit3=左前, bit2=左中, bit1=右中, bit0=右前
    if(SENSOR1_DETECTED == BLACK_LINE) sensors |= 0b1000;  // 左前传感器
    if(SENSOR2_DETECTED == BLACK_LINE) sensors |= 0b0100;  // 左中传感器
    if(SENSOR3_DETECTED == BLACK_LINE) sensors |= 0b0010;  // 右中传感器
    if(SENSOR4_DETECTED == BLACK_LINE) sensors |= 0b0001;  // 右前传感器

    return sensors;
}

/**
  * @brief  更新最后检测到黑线的方向
  * @param  sensors: 传感器状态
  * @retval 无
  */
static void UpdateLastDetectedSide_4Way(uint8_t sensors) {
    if (sensors & 0b1100) {  // 左侧传感器检测到黑线
        lastDetectedSide = 0;
    } else if (sensors & 0b0011) {  // 右侧传感器检测到黑线
        lastDetectedSide = 1;
    }
}

/**
  * @brief  处理正常循迹状态
  * @param  sensors: 传感器状态
  * @retval 无
  */
static void HandleNormalState_4Way(uint8_t sensors) {
    // 更新最后检测到黑线的方向
    UpdateLastDetectedSide_4Way(sensors);
    
    // 如果检测到黑线，重置丢线计数器
    if (sensors != 0b0000) {
        lostLineCount = 0;
    }
    
    // 根据传感器状态判断行为
    switch(sensors) {
        /********** 十字线处理（仅启用检测时生效）**********/
#if ENABLE_CROSSING_DETECTION
        // 十字线检测启用时，四个传感器都检测到黑线
        case 0b1111:
            carState = STATE_STOPPED; // 停车
            LOG_INFO("[SENSOR:%s] Crossing detected - Car_Stop", Track_SensorToBinary(sensors));
            break;
#endif

        /********** 正常直行情况 **********/
        case 0b0110:  // 中间两个检测到
            Car_Forward(SPEED_FORWARD);
            break;

        /********** 转向处理 **********/
        // 左前传感器检测到黑线，进入强转预检测阶段
        case 0b1000:
            Car_SpinLeft(SPEED_STRONG_TURN_PRECHECK);
            break;

        // 左中传感器检测到黑线，小角度左转
        case 0b0100:
            Car_TurnLeft(SPEED_SMALL_TURN_SLOW, SPEED_SMALL_TURN_FAST);
            strongTurnCheckCount = 0;
            break;

        // 右中传感器检测到黑线，小角度右转
        case 0b0010:
            Car_TurnRight(SPEED_SMALL_TURN_FAST, SPEED_SMALL_TURN_SLOW);
            strongTurnCheckCount = 0;
            break;

        // 右前传感器检测到黑线，进入强转预检测阶段
        case 0b0001:
            Car_SpinRight(SPEED_STRONG_TURN_PRECHECK);
            break;

        
        /********** 左转处理（左侧多传感器）**********/
        case 0b1100:  // 左边两个
            strongTurnCheckCount = 1;
            carState = STATE_TURNING_LEFT;
            LOG_INFO("[SENSOR:%s] Enter strong turn pre-check, direction=LEFT", Track_SensorToBinary(sensors));
            break;
 
        /********** 右转处理（右侧多传感器）**********/
        case 0b0011:  // 右边两个
            strongTurnCheckCount = 1;
            carState = STATE_TURNING_RIGHT;
            LOG_INFO("[SENSOR:%s] Enter strong turn pre-check, direction=RIGHT", Track_SensorToBinary(sensors));        
            break;
        
        /********** 左转处理（丁字路口）**********/
        case 0b1110:  // 左丁字路口
            strongTurnCheckCount = 1;
            Car_Forward(SPEED_FORWARD);
            carState = STATE_TURNING_LEFT;
            LOG_INFO("0b1110STATE_TURNING_LEFT");
            break;
        
        /********** 右转处理（丁字路口）**********/
        case 0b0111:  // 右丁字路口
            strongTurnCheckCount = 1;
            Car_Forward(SPEED_FORWARD);
            carState = STATE_TURNING_RIGHT;
            LOG_INFO("0b0111STATE_TURNING_RIGHT");
            break;

        /********** 丢失线路处理 **********/
        case 0b0000:
            // 计数防抖：连续多次检测到全零才判定为丢失线路
            lostLineCount++;
            if (lostLineCount >= LOST_LINE_THRESHOLD) {
                // 根据最后检测到黑线的方向进行搜索
                if (lastDetectedSide == 0) {
                    Car_SpinLeft(SPEED_SEARCH);
                    LOG_INFO("[SENSOR:%s] Lost line, searching left", Track_SensorToBinary(sensors));
                } else {
                    Car_SpinRight(SPEED_SEARCH);
                    LOG_INFO("[SENSOR:%s] Lost line, searching right", Track_SensorToBinary(sensors));
                }
                lostLineCount = 0;  // 重置计数
            }
            // 未达到丢线阈值，保持当前电机状态
            break;

        /********** 未识别模式 **********/
        default:
            // 未识别模式，继续前进
            Car_Forward(SPEED_FORWARD);
//            LOG_INFO("[SENSOR:%s] Unknown pattern", Track_SensorToBinary(sensors));
            break;
    }
}

/**
  * @brief  处理统一左转状态（丁字路口、斜角、丢失线路搜索）
  * @param  sensors: 传感器状态
  * @retval 无
  */
static void HandleTurningLeft_4Way(uint8_t sensors) {
    // 预检测阶段：缓慢直行，检测是否出现全白
    if (strongTurnCheckCount > 0) {
        Car_Forward(SPEED_FORWARD);
        
        if (sensors == 0b0000) {
            LOG_INFO("[SENSOR:%s] Detected all white, confirmed LEFT strong turn", Track_SensorToBinary(sensors));
            strongTurnCheckCount = 0;
        } else {
            strongTurnCheckCount++;
            if (strongTurnCheckCount > STRONG_TURN_CHECK_MAX) {
                LOG_INFO("[SENSOR:%s] No all-white detected, back to normal tracking", Track_SensorToBinary(sensors));
                strongTurnCheckCount = 0;
                carState = STATE_NORMAL_TRACKING;
                return;
            }
            return;
        }
    }
    
    // 强转执行阶段：旋转直到中间传感器检测到黑线
    if (sensors & 0b0110) {
        LOG_INFO("Left turn complete - found line");
        carState = STATE_NORMAL_TRACKING;
        strongTurnCheckCount = 0;
    }
    else {
        Car_SpinLeft(SPEED_SPIN);
    }
}


/**
  * @brief  处理统一右转状态（丁字路口、斜角、丢失线路搜索）
  * @param  sensors: 传感器状态
  * @retval 无
  */
static void HandleTurningRight_4Way(uint8_t sensors) {
    // 预检测阶段：缓慢直行，检测是否出现全白
    if (strongTurnCheckCount > 0) {
        Car_Forward(SPEED_FORWARD);
        
        if (sensors == 0b0000) {
            LOG_INFO("[SENSOR:%s] Detected all white, confirmed RIGHT strong turn", Track_SensorToBinary(sensors));
            strongTurnCheckCount = 0;
        } else {
            strongTurnCheckCount++;
            if (strongTurnCheckCount > STRONG_TURN_CHECK_MAX) {
                LOG_INFO("[SENSOR:%s] No all-white detected, back to normal tracking", Track_SensorToBinary(sensors));
                strongTurnCheckCount = 0;
                carState = STATE_NORMAL_TRACKING;
                return;
            }
            return;
        }
    }
    
    // 强转执行阶段：旋转直到中间传感器检测到黑线
    if (sensors & 0b0110) {
        LOG_INFO("Right turn complete - found line");
        carState = STATE_NORMAL_TRACKING;
        strongTurnCheckCount = 0;
    }
    else {
        Car_SpinRight(SPEED_SPIN);
    }
}

/**
  * @brief  循迹模式任务
  * @param  无
  * @retval 无
  */
void TrackMode_Task(void) {
    uint8_t sensors = ReadSensors_4Way();
    LOG_INFO("State: %d, Sensors: %s, lostLineCount: %d", carState, Track_SensorToBinary(sensors), lostLineCount);
    
#if ENABLE_OBSTACLE_DETECTION
    // 超声波避障检测（最高优先级，任何状态都有效）
    if (carState != STATE_OBSTACLE_AVOIDING) {
        float distance = Ultrasound_GetCurDistance();
        if (distance > 0 && distance < OBSTACLE_DISTANCE_THRESHOLD) {
            LOG_INFO("Obstacle detected! Distance: %.2f cm", distance);
            Car_Stop();
            carState = STATE_OBSTACLE_AVOIDING;
        }
    }
#endif

    // 状态机处理
    switch (carState) {
#if ENABLE_COUNTDOWN_START
        case STATE_COUNTDOWN:
        {
            static uint32_t countdownStartTime = 0;
            static uint8_t countdownInit = 0;
            
            // 首次进入倒计时状态，记录开始时间
            if (!countdownInit) {
                countdownStartTime = Get_SysCurTime();
                countdownInit = 1;
                Car_Stop();
                LOG_INFO("Countdown started, waiting %d ms...", COUNTDOWN_DURATION_MS);
            }
            
            // 检查倒计时是否完成
            if (Get_SysCurTime() - countdownStartTime >= COUNTDOWN_DURATION_MS) {
                countdownInit = 0;  // 重置标志
                carState = STATE_NORMAL_TRACKING;
                LOG_INFO("Countdown complete, starting tracking...");
            }
            break;
        }
#endif

        case STATE_NORMAL_TRACKING:
            HandleNormalState_4Way(sensors);
            break;

        case STATE_TURNING_LEFT:
            HandleTurningLeft_4Way(sensors);
            break;

        case STATE_TURNING_RIGHT:
            HandleTurningRight_4Way(sensors);
            break;

        case STATE_STOPPED:
            // 停止状态
            Car_Stop();
//            carState = STATE_NORMAL_TRACKING; // 打开注释在停止状态等待完成后恢复正常循迹
            LOG_INFO("Exit stop, back to normal");
            break;

#if ENABLE_OBSTACLE_DETECTION
        case STATE_OBSTACLE_AVOIDING:
        {
            float distance = Ultrasound_GetCurDistance();
            // 障碍物移除后，恢复到正常循迹
            if (distance > OBSTACLE_DISTANCE_THRESHOLD * 1.2f || distance < 0) {  // 增加 20% 回差
                LOG_INFO("Obstacle cleared! Distance: %.2f cm, resuming tracking", distance);
                carState = STATE_NORMAL_TRACKING;
            }
            break;
        }
#endif
    }
}

#endif  // TRACK_SENSOR_NUM_4



#ifdef TRACK_SENSOR_NUM_8
// ============================================
// 8路传感器 - PID控制
// ============================================

static uint8_t lastDetectedSide = 0;  // 最后检测到黑线的一侧：0=左侧, 1=右侧
static uint8_t strongTurnCheckCount = 0;  // 强转阶段标志：0=预检测阶段, 1=强转执行阶段
static uint8_t strongTurnBlackCount = 0;  // 预检测阶段连续检测到黑线的次数


// PID控制器计算（位置式PID）
// @param target: 目标值（期望的位置偏差，通常为0表示黑线中心）
// @param current: 当前值（当前检测到的位置偏差）
// @return: PID输出值
static float PID_Calculate(float target, float current) {
    float Kp = 600.0f, Ki = 0.0f, Kd = 500.0f;

    static float bias, pwm, integralBias, lastBias;
    bias = current - target;                             // 计算偏差
    integralBias += bias;                               // 求出偏差的积分
    
    // 积分限幅，暂时不用
    // if (integralBias > 100.0f) integralBias = 100.0f;
    // if (integralBias < -100.0f) integralBias = -100.0f;
    
    pwm = Kp * bias + Ki * integralBias + Kd * (bias - lastBias);  // 位置式PID控制器
    lastBias = bias;                                    // 保存上一次偏差 
    
    return pwm;    
}


// 根据PID输出控制电机
static void PID_ControlMotor(float pidOutput, uint16_t baseSpeed) {
    int16_t leftSpeed, rightSpeed;
    
    // pidOutput > 0：需要向右转，左轮加速，右轮减速
    // pidOutput < 0：需要向左转，左轮减速，右轮加速
    // 代码逻辑相同，不需要if/else
    leftSpeed = baseSpeed + (int16_t)pidOutput;
    rightSpeed = baseSpeed - (int16_t)pidOutput;
    
    // 速度限幅（允许负速度实现原地转向）
    if (leftSpeed > PID_SPEED_MAX) leftSpeed = PID_SPEED_MAX;
    if (leftSpeed < PID_SPEED_MIN) leftSpeed = PID_SPEED_MIN;
    if (rightSpeed > PID_SPEED_MAX) rightSpeed = PID_SPEED_MAX;
    if (rightSpeed < PID_SPEED_MIN) rightSpeed = PID_SPEED_MIN;
    
//    // 调试日志
//    LOG_INFO("PID_Motor: base=%d, pid_out=%.1f, L=%d, R=%d", 
//              baseSpeed, pidOutput, leftSpeed, rightSpeed);
    
    // 控制电机
    Car_SetSpeed(leftSpeed, rightSpeed);
}



// 读取8路传感器状态
uint8_t ReadSensors_8Way(void) {
    uint8_t sensors = 0;
    
    // 位映射：从左到右 bit7-bit0
    if(SENSOR1_DETECTED == BLACK_LINE) sensors |= 0b10000000;  // 最左
    if(SENSOR2_DETECTED == BLACK_LINE) sensors |= 0b01000000;  // 左3
    if(SENSOR3_DETECTED == BLACK_LINE) sensors |= 0b00100000;  // 左2
    if(SENSOR4_DETECTED == BLACK_LINE) sensors |= 0b00010000;  // 左1
    if(SENSOR5_DETECTED == BLACK_LINE) sensors |= 0b00001000;  // 右1
    if(SENSOR6_DETECTED == BLACK_LINE) sensors |= 0b00000100;  // 右2
    if(SENSOR7_DETECTED == BLACK_LINE) sensors |= 0b00000010;  // 右3
    if(SENSOR8_DETECTED == BLACK_LINE) sensors |= 0b00000001;  // 最右
    
    return sensors;
}

// 计算8路传感器的位置偏差（范围-7到+7）
// 规则：强转向由状态机STATE_TURNING_LEFT/RIGHT处理
static float CalculatePosition_8Way(uint8_t sensors) {
    float position = 0.0f;
    
    switch(sensors) {
        /********** 直线行驶 **********/
        case 0b00011000:  // 左1+右1（中间两个传感器）
            position = 0.0f;
            break;
            
        /********** 小角度转向（-1到+1）**********/
        case 0b00010000:  // 只有左1
            position = -1.0f;
            break;
        case 0b00001000:  // 只有右1
            position = 1.0f;
            break;
            
        /********** 小角度转向（-2到+2）**********/
        case 0b00110000:  // 左1+左2
            position = -2.0f;
            break;
        case 0b00001100:  // 右1+右2
            position = 2.0f;
            break;
            
        /********** 中等角度转向（-3到+3）**********/
        case 0b00100000:  // 只有左2
            position = -3.0f;
            break;
        case 0b00000100:  // 只有右2
            position = 3.0f;
            break;
            
        /********** 较大角度转向（-4到+4）**********/
        case 0b01100000:  // 左2+左3
            position = -4.0f;
            break;
        case 0b00000110:  // 右2+右3
            position = 4.0f;
            break;
            
        /********** 大角度转向（-5到+5）**********/
        case 0b01000000:  // 只有左3
            position = -5.0f;
            break;
        case 0b00000010:  // 只有右3
            position = 5.0f;
            break;
            
        /********** 最大角度转向（-6到+6）**********/
        case 0b11000000:  // 左3+最左
            position = -6.0f;
            break;
        case 0b00000011:  // 右3+最右
            position = 6.0f;
            break;
            
        /********** 极限角度（-7到+7）**********/
        case 0b10000000:  // 只有最左
            position = -7.0f;
            break;
        case 0b00000001:  // 只有最右
            position = 7.0f;
            break;
                 
        /********** 十字路口（全部检测）**********/
        case 0b11111111:  // 全部传感器
            position = 0.0f;
            break;
            
        /********** 默认情况（多传感器组合）**********/
        default:
            // 多传感器检测，计算平均位置
            {
                int16_t weightedSum = 0;
                uint8_t sensorCount = 0;
                
                if (sensors & 0b10000000) { weightedSum += -7;  sensorCount++; }  // 最左
                if (sensors & 0b01000000) { weightedSum += -5;  sensorCount++; }  // 左3
                if (sensors & 0b00100000) { weightedSum += -3;  sensorCount++; }  // 左2
                if (sensors & 0b00010000) { weightedSum += -1;  sensorCount++; }  // 左1
                if (sensors & 0b00001000) { weightedSum += 1;   sensorCount++; }  // 右1
                if (sensors & 0b00000100) { weightedSum += 3;   sensorCount++; }  // 右2
                if (sensors & 0b00000010) { weightedSum += 5;   sensorCount++; }  // 右3
                if (sensors & 0b00000001) { weightedSum += 7;   sensorCount++; }  // 最右
                
                if (sensorCount > 0) {
                    position = (float)weightedSum / sensorCount;
                }
            }
            break;
    }
    
    return position;
}

// 更新最后检测到黑线的方向（8路）
// 优先级：最外侧传感器 > 传感器数量多的一侧
static void UpdateLastDetectedSide_8Way(uint8_t sensors) {
    // 优先判断最外侧传感器
    if (sensors & 0b10000000) {  // 最左检测到黑线
        lastDetectedSide = 0;
        return;
    }
    if (sensors & 0b00000001) {  // 最右检测到黑线
        lastDetectedSide = 1;
        return;
    }
    
    // 如果最外侧都没有，判断哪一侧传感器数量更多
    uint8_t leftCount = 0, rightCount = 0;
    if (sensors & 0b01000000) leftCount++;  // 左3
    if (sensors & 0b00100000) leftCount++;  // 左2
    if (sensors & 0b00010000) leftCount++;  // 左1
    if (sensors & 0b00001000) rightCount++; // 右1
    if (sensors & 0b00000100) rightCount++; // 右2
    if (sensors & 0b00000010) rightCount++; // 右3
    
    if (leftCount > rightCount) {
        lastDetectedSide = 0;
    } else if (rightCount > leftCount) {
        lastDetectedSide = 1;
    }
    // 如果数量相等，保持原来的方向不变
}

// 检测强转向条件（8路）
// 返回值：0=强左转, 1=强右转, 2=非强转向
// 按照左右传感器数量差判断：左侧明显多于右侧则左强转，反之右强转
static uint8_t CheckStrongTurn_8Way(uint8_t sensors) {
    // 统计左侧传感器数量（bit7-bit4：最左、左3、左2、左1）
    uint8_t leftCount = 0;
    if (sensors & 0b10000000) leftCount++;
    if (sensors & 0b01000000) leftCount++;
    if (sensors & 0b00100000) leftCount++;
    if (sensors & 0b00010000) leftCount++;
    
    // 统计右侧传感器数量（bit3-bit0：右1、右2、右3、最右）
    uint8_t rightCount = 0;
    if (sensors & 0b00001000) rightCount++;
    if (sensors & 0b00000100) rightCount++;
    if (sensors & 0b00000010) rightCount++;
    if (sensors & 0b00000001) rightCount++;

    
    // 左侧明显多于右侧（数量差>=2），且左侧至少有3个检测到 → 左强转
    if (leftCount >= rightCount + 2 && leftCount >= 3) {
        LOG_DEBUG("8Way: strong turn check - left=%d, right=%d", leftCount, rightCount);
        return 0;  // 强左转
    }
    // 右侧明显多于左侧（数量差>=2），且右侧至少有3个检测到 → 右强转
    if (rightCount >= leftCount + 2 && rightCount >= 3) {
        LOG_DEBUG("8Way: strong turn check - left=%d, right=%d", leftCount, rightCount);
        return 1;  // 强右转
    }
    return 2;  // 非强转向
}

// 处理正常巡线状态（8路PID控制）
static void HandleNormalState_8Way(uint8_t sensors) {
    // 更新最后检测到黑线的方向
    UpdateLastDetectedSide_8Way(sensors);

    // 检测强转向条件
    uint8_t strongTurn = CheckStrongTurn_8Way(sensors);
    if (strongTurn != 2) {
        // 检测到强转向条件，先执行一次PID控制再进入强转状态
        float position = CalculatePosition_8Way(sensors);
        PID_ControlMotor(PID_Calculate(0.0f, position), PID_BASE_SPEED);
        
        carState = (strongTurn == 0) ? STATE_TURNING_LEFT : STATE_TURNING_RIGHT;
        strongTurnCheckCount = 0;
        LOG_INFO("8Way: Enter pre-strong turn, direction=%d", strongTurn == 0 ? -1 : 1);
        return;
    }
    
    // 全零，表示可能丢失线路
    if (sensors == 0b00000000) {
        lostLineCount++;
        if (lostLineCount >= LOST_LINE_THRESHOLD) {
            if (lastDetectedSide == 0) {
                Car_SetSpeed(-SPEED_SPIN, SPEED_SPIN);
                LOG_INFO("8Way: Lost line, rotating left");
            } else {
                Car_SetSpeed(SPEED_SPIN, -SPEED_SPIN);
                LOG_INFO("8Way: Lost line, rotating right");
            }
            return;
        }
        // 未达到丢线阈值，保持当前电机状态
        return;
    }
    
    // 检测到黑线，重置丢线计数器
    lostLineCount = 0;
    
    float position = CalculatePosition_8Way(sensors);
    PID_ControlMotor(PID_Calculate(0.0f, position), PID_BASE_SPEED);
    
}

// 处理强转向状态（8路）
// 预检测阶段：继续PID循迹，判断是否真的需要强转
// 直角转弯：检测到强转条件 → 全白 → 需要强转
// 大转弯：持续检测到黑线 → 不需要强转，返回正常循迹
static void HandleStrongTurnState_8Way(uint8_t sensors) {
    // 如果检测到黑线，重置丢线计数器
    if (sensors != 0b00000000) {
        lostLineCount = 0;
    }
    
    // 预检测阶段：判断是否真的需要强转
    if (strongTurnCheckCount == 0) {
        if (sensors != 0b00000000) {
            // 保持当前方向，继续PID循迹
            PID_ControlMotor(PID_Calculate(0.0f, CalculatePosition_8Way(sensors)), PID_BASE_SPEED);
            
            strongTurnBlackCount++;
            if (strongTurnBlackCount >= 20) {
                strongTurnBlackCount = 0;
                carState = STATE_NORMAL_TRACKING;
                LOG_INFO("8Way: Continuous black line detected, big curve, back to PID");
            }
        } else {
            strongTurnCheckCount = 1;
            strongTurnBlackCount = 0;
            LOG_INFO("8Way: Detected all white, confirmed right-angle turn");
        }
        return;
    }
    
    // 强转执行阶段：确认需要强转后，执行旋转直到检测到黑线
    // 条件：中间传感器(左1+右1)检测到黑线
    if (sensors != 0b00000000) {
        uint8_t innerSensors = sensors & 0b00011000;
        if (innerSensors != 0) {
            // 恢复到正常循迹
            strongTurnCheckCount = 0;
            carState = STATE_NORMAL_TRACKING;
            LOG_INFO("8Way: Strong turn complete, back to normal");
            HandleNormalState_8Way(sensors);
            return;
        }
    }
    
    // 继续强转向
    if (carState == STATE_TURNING_LEFT) {
        Car_SpinLeft(SPEED_SPIN);
        LOG_INFO("8Way: Strong turning LEFT");
    } else {
        Car_SpinRight(SPEED_SPIN);
        LOG_INFO("8Way: Strong turning RIGHT");
    }
}
// 8路传感器主函数
void TrackMode_Task(void) {
    uint8_t sensors = ReadSensors_8Way();
//    LOG_INFO("8Way: [%s] ", Track_SensorToBinary(sensors));

    // 十字路口检测（最高优先级，任何状态都有效）
#if ENABLE_CROSSING_DETECTION
    if (sensors == 0b11111111) {
        carState = STATE_STOPPED;
        LOG_INFO("8Way: Crossing detected - Car_Stop");
        return;
    }
#endif

#if ENABLE_OBSTACLE_DETECTION
    // 超声波避障检测（最高优先级，任何状态都有效）
    if (carState != STATE_OBSTACLE_AVOIDING) {
        float distance = Ultrasound_GetCurDistance();
        if (Ultrasound_IsDataValid() && distance > 0 && distance < OBSTACLE_DISTANCE_THRESHOLD) {
            LOG_INFO("8Way: Obstacle detected! Distance: %.2f cm", distance);
            Car_Stop();
            carState = STATE_OBSTACLE_AVOIDING;
        }
    }
#endif
    
    // 根据状态处理
    switch (carState) {
#if ENABLE_COUNTDOWN_START
        case STATE_COUNTDOWN:
        {
            static uint32_t countdownStartTime = 0;
            static uint8_t countdownInit = 0;
            
            // 首次进入倒计时状态，记录开始时间
            if (!countdownInit) {
                countdownStartTime = Get_SysCurTime();
                countdownInit = 1;
                Car_Stop();
                LOG_INFO("8Way: Countdown started, waiting %d ms...", COUNTDOWN_DURATION_MS);
            }
            
            // 检查倒计时是否完成
            if (Get_SysCurTime() - countdownStartTime >= COUNTDOWN_DURATION_MS) {
                countdownInit = 0;  // 重置标志
                carState = STATE_NORMAL_TRACKING;
                LOG_INFO("8Way: Countdown complete, starting tracking...");
            }
            break;
        }
#endif

        case STATE_NORMAL_TRACKING:
            HandleNormalState_8Way(sensors);
            break;
           
        case STATE_TURNING_LEFT:
        case STATE_TURNING_RIGHT:
            HandleStrongTurnState_8Way(sensors);
            break;
           
        case STATE_STOPPED:
            // 停止状态
            Car_Stop();
//            carState = STATE_NORMAL_TRACKING; // 打开注释在停止状态等待完成后恢复正常循迹
            LOG_INFO("Exit stop, back to normal");
            break;

#if ENABLE_OBSTACLE_DETECTION
        case STATE_OBSTACLE_AVOIDING:
        {
            float distance = Ultrasound_GetCurDistance();
            // 障碍物移除后，恢复到正常循迹
            if (distance > OBSTACLE_DISTANCE_THRESHOLD * 1.2f) {  // 增加 20% 回差
                LOG_INFO("8Way: Obstacle cleared! Distance: %.2f cm, resuming tracking", distance);
                carState = STATE_NORMAL_TRACKING;
            }
            break;
        }
#endif
    }
}

#endif  // TRACK_SENSOR_NUM_8


