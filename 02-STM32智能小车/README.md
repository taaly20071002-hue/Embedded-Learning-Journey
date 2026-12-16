# STM32 智能小车（循迹 · 避障 · 跟随 · 蓝牙遥控）

基于 **STM32F103C8** 的四模式智能小车项目 —— 从裸机多任务框架到 PID 控制，
完整记录硬件接线、软件架构、模块实现、调试踩坑与学习问答。

![car-1](photos/car-1.jpg)
![car-2](photos/car-2.jpg)

---

## 功能一览

| 模式 | 触发指令 | 说明 |
|---|---|---|
| **IDLE 空闲** | 蓝牙 'A' | 手动机动（蓝牙方向键） |
| **TRACK 循迹** | 蓝牙 'B' | 4 路红外循迹 / 8 路 PID 循迹 + 直角弯检测 |
| **AVOID 避障** | 蓝牙 'C' | 超声波 + 舵机扫描左右，选路绕行 |
| **FOLLOW 跟随** | 蓝牙 'D' | 超声波 P 控制，保持 20cm 跟随 |

**附加功能**：蓝牙遥控（前进/后退/转向/调速）、电池电压监测（低电 LED 闪烁）、
OLED 状态显示、串口日志（USART1 115200 输出）。

---

## 硬件清单

| 部件 | 型号 | 关键参数 |
|---|---|---|
| **主控** | STM32F103C8（蓝丸板） | 72MHz / 64KB Flash / 20KB RAM |
| **电机驱动** | TB6612 | 双路 H 桥，PWM + 方向控制 |
| **直流电机 ×2** | — | 带减速箱 |
| **舵机** | SG90 | 0.1~0.2s/60°，20ms 周期 |
| **超声波** | HC-SR04 | 2~400cm，10μs 触发 |
| **循迹传感器** | 4 路 / 8 路红外 | 黑线=0，白=1 |
| **蓝牙模块** | HC-05 | USART2 9600bps |
| **显示屏** | OLED 0.96" | 软件 I2C（PB6/PB7） |
| **电池** | 12V 锂电池（3S） | 满电 12.6V，空电 9V，1500mAh |
| **LED** | 板载 PC13 | 低电平点亮 |

---

## 引脚分配（完整）

### 电机（TB6612）
| 信号 | 引脚 | 模式 |
|---|---|---|
| 左 PWM（TIM4_CH3） | PB8 | AF_PP |
| 右 PWM（TIM4_CH4） | PB9 | AF_PP |
| AIN1 / AIN2 | PA4 / PA5 | Out_PP |
| BIN1 / BIN2 | PA8 / PA11 | Out_PP |

### 超声波（HC-SR04）
| 信号 | 引脚 | 模式 |
|---|---|---|
| Trig | PA7 | Out_PP |
| Echo | PA6 | 输入捕获 TIM3_CH1（上升沿）+ CH2（下降沿） |

### 舵机
| 信号 | 引脚 | 模式 |
|---|---|---|
| PWM（TIM2_CH2） | PA1 | AF_PP（PSC=71 → 1μs/计数，ARR=19999 → 20ms） |

### 循迹（8 路，实际用 4 路）
| 传感器 | 引脚 |
|---|---|
| S1 ~ S4 | PB12 / PB13 / PB14 / PB15 |
| S5 ~ S8 | PB1 / PB3 / PB4 / PB5 |

> ⚠️ **PB3 / PB4 是 JTAG 引脚** → 代码里用
> `GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE)` 禁用 JTAG 释放出来（保留 SWD）。

### 通信 / 显示 / 其它
| 用途 | 引脚 | 说明 |
|---|---|---|
| 蓝牙 HC-05（USART2） | PA2 TX / PA3 RX | 9600bps |
| 日志串口（USART1） | PA9 TX / PA10 RX | 115200bps |
| OLED SCL / SDA | PB6 / PB7 | 软件 I2C |
| 电池检测 | PB0（ADC1_CH8） | 300k/100k 分压 → ÷4 |
| LED | PC13 | 低电平点亮 |
| SWD 下载 | PA13/PA14 | 不能动 |

---

## 软件架构

```
main()
 ├── System_Init()   SysTick 1ms / LOG_USART 115200 / OLED
 ├── Driver_Init()   LED / Motor / BT / Servo / HCSR04 / TrackSensor / Battery
 ├── App_Init()      TaskApp_Init() —— 创建 6 个任务
 └── while(1) Scheduler_Run()   ← 裸机调度器（1ms 节拍）
```

**任务表（`TaskApp_Init`）：**

| 任务 | 周期 | 做什么 |
|---|---|---|
| `TASK_LED` | 500ms | LED 翻转（低电时启用） |
| `TASK_BT` | 100ms | 蓝牙接收命令 + 每秒回报状态 |
| `TASK_DISPLAY` | 500ms | OLED 刷新（模式/传感器/距离/电压） |
| `TASK_IDLE_MODE` | 10ms | **模式分派** → 调对应模式的 Task |
| `TASK_ULTRASOUND` | 20ms | 超声波测距状态机 |
| `TASK_BATTERY` | 300ms | 电池电压采集 |

**模式分派（`ModeTask_Dispatch`）：**

```
systemCurrentMode = IDLE_MODE   → IdleMode_Task()   （安全检测）
                  = TRACK_MODE  → TrackMode_Task()  （循迹）
                  = AVOID_MODE  → AvoidMode_Task()  （避障）
                  = FOLLOW_MODE → FollowMode_Task() （跟随）
```

**三层结构：**

```
App/       业务逻辑（模式状态机、任务调度入口）
Driver/    外设驱动（电机/舵机/超声波/循迹/蓝牙/电池/LED）
System/    系统服务（任务调度器、延时、日志串口、OLED、数学工具）
Core/      启动文件、寄存器定义、中断向量
Libraries/ ST 标准外设库
Project/   Keil 工程（SmartCar.uvprojx）
```

---

## 源码目录

```
src/
├── App/
│   ├── main.c              系统入口
│   ├── task_app.c/h        任务创建 + 模式分派
│   ├── track_app.c/h       循迹（4 路 / 8 路 PID）
│   ├── avoid_app.c/h       避障状态机（8 状态）
│   ├── follow_app.c/h      跟随（P 控制）
│   ├── bt_app.c/h          蓝牙遥控 + 状态回报
│   ├── ultrasound_app.c/h  超声波测距状态机
│   ├── battery_app.c/h     电池监测 + 低电提醒
│   └── led_app.c/h         LED 任务
├── Driver/
│   ├── motor_driver.c/h    TB6612
│   ├── servo_driver.c/h    SG90（TIM2_CH2）
│   ├── hcsr04_driver.c/h   HC-SR04（TIM3 输入捕获）
│   ├── tracksensor_driver.c/h  4/8 路红外
│   ├── bt_driver.c/h       HC-05（USART2）
│   ├── battery_driver.c/h  ADC1 分压采样
│   └── led_driver.c/h      PC13 LED
├── System/
│   ├── task_scheduler.c/h  裸机任务调度器（时间戳法）
│   ├── delay.c/h           Delay_Nus / Delay_Nms（SysTick）
│   ├── log_usart.c/h       USART1 日志（printf 重定向）
│   ├── oled.c/h            OLED 驱动（软件 I2C）
│   └── utils_math.c/h      Abs / Constrain_Int / SumCheck / BubbleSort
├── Core/                    startup_stm32f10x_hd.s / core_cm3 / system_stm32f10x
├── Libraries/               STM32F10x 标准外设库
└── Project/                 SmartCar.uvprojx（Keil MDK 工程）
```

---

## 快速开始

1. **Keil MDK 5** 打开 `src/Project/SmartCar.uvprojx`
2. 确认器件：**STM32F103C8**（Device）
3. 编译（F7）→ 应有 0 Error
4. **ST-Link** 连接 SWD（PA13/PA14）→ 下载（F8）
5. 上电 → OLED 显示模式 → 用蓝牙 APP 发 `A/B/C/D` 切换模式

**蓝牙指令表：**

| 字符 | 功能 | 字符 | 功能 |
|---|---|---|---|
| `A` | IDLE 模式 | `G` | 前进 |
| `B` | 循迹模式 | `H` | 原地左转 |
| `C` | 避障模式 | `I` | 停止 |
| `D` | 跟随模式 | `J` | 原地右转 |
| `E` | 速度 +10% | `K` | 后退 |
| `F` | 速度 -10% | — | — |

> 动作命令（G/H/I/J/K）有 **200ms 超时保护** —— 超过 200ms 没收到新指令就自动停车，
> 防止蓝牙断线时小车失控。

---

## 关键参数速查

| 模块 | 参数 | 值 |
|---|---|---|
| 电机 PWM | PSC / ARR | 1（不分频）/ 7199 → **10kHz** |
| 电机 PWM | 满量程 `MOTOR_PWM_MAX_VALUE` | **7199**（不是 2000！） |
| 舵机 | PSC / ARR | 71 / 19999 → **20ms（50Hz）** |
| 舵机 | 中位 `CENTER_PULSE` | 1550μs |
| 超声波 | PSC / ARR | 71 / 65535 → **1μs/计数** |
| 超声波 | 距离公式 | `距离 = 脉宽 × 0.034 ÷ 2` |
| 循迹 | 直行速度 `SPEED_FORWARD` | 1400 |
| 避障 | 触发距离 `AVOID_DISTANCE` | 20cm |
| 避障 | 扫描角度 `SCAN_ANGLE` | ±60° |
| 跟随 | 目标距离 `TARGET_DISTANCE` | 20cm |
| 跟随 | 死区 `FOLLOW_DEAD_ZONE` | 1cm |
| 跟随 | Kp | 200 |
| 电池 | 分压比 | 4（300k + 100k） |
| 电池 | 低电阈值 | 11.0V |
| 电池 | ADC | 12MHz / 采样 239.5 周期 / 8 次平均 |

---

## 📚 文档

| 文档 | 内容 |
|---|---|
| [00-硬件与接线](docs/00-硬件与接线.md) | 完整引脚表、接线说明、电源注意 |
| [01-软件架构](docs/01-软件架构.md) | main 流程、任务调度器、模式分派 |
| [02-超声波测距](docs/02-超声波测距.md) | HC-SR04 + TIM3 输入捕获 + 数据表 |
| [03-避障模式](docs/03-避障模式.md) | 8 状态状态机 + 舵机扫描 |
| [04-跟随模式](docs/04-跟随模式.md) | P 控制 + 误差/速度计算 |
| [05-电池监测](docs/05-电池监测.md) | ADC + 分压 + 锂电池特性 |
| [06-循迹模式](docs/06-循迹模式.md) | 4 路寻迹 + 8 路 PID + 直角弯 |
| [07-蓝牙遥控](docs/07-蓝牙遥控.md) | USART2 + 命令表 + 超时保护 |
| [09-调试问题与解决方案](docs/09-调试问题与解决方案.md) | **30+ 个真实踩坑**（现象→原因→解决） |
| [10-学习问答记录](docs/10-学习问答记录.md) | **学习过程中的 60+ 个问答**（GPIO/定时器/I2C…） |

---

## ⚠️ 本工程已知的几个问题（详见调试试文档）

| 级别 | 问题 | 位置 |
|---|---|---|
| 🔴 | 超声波数据无效时仍前进（应停车） | `avoid_app.c` |
| 🔴 | 跟随模式：数据无效时车保持上次速度 | `follow_app.c` |
| 🔴 | `Get_BatteryVoltage_Int()` 声明但未实现 | `battery_app.h` |
| 🟡 | `Car_TurnLeft` / `Car_TurnRight` 实现完全一样 | `motor_driver.c` |
| 🟡 | `BubbleSort` 只跑一轮比较（不是完整排序） | `utils_math.c` |
| 🟡 | 避障 `MEASURE_LEFT/RIGHT` 无超时保护可能卡死 | `avoid_app.c` |

---

## 致谢

- 教程/源码参考：江协科技（STM32 入门教程）、普中科技（51 单片机）
- 本项目文档：由学习过程中的问答 + 代码阅读整理而成
