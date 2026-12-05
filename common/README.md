# 公共文件说明

## Start/ 目录

这里存放 STM32F103 的**启动文件 + 标准库头文件**，是一份公共副本。

**为什么放在这里？**
```
每个工程都包含一份 Start/ 会有 41 份重复，
其中 stm32f10x.h 单个就有 619KB → 共 25MB
为了保持仓库干净，提取成公共目录
```

**包含的文件：**

| 文件 | 作用 |
|---|---|
| `startup_stm32f10x_md.s` | 启动文件（中断向量表 + Reset_Handler） |
| `system_stm32f10x.c/h` | 系统时钟初始化（72MHz） |
| `core_cm3.c/h` | Cortex-M3 内核寄存器定义 |
| `stm32f10x.h` | STM32F103 全部外设寄存器定义 |

## 如何编译某个工程

```
① 拷贝 common/Start/ 到目标工程目录（如 02-STM32基础外设/3-1 LED闪烁/）
② 还需要 ST 标准外设库（Libraries/），可从 ST 官网或 STM32Cube 获取
③ 用 Keil MDK 打开 Project.uvprojx
④ 在 Keil 里添加 Start/ 和 Libraries/ 到工程
⑤ 编译、下载
```

**为什么仓库里没有 `Libraries/`（标准库）？**
```
· ST 官方提供，从 ST 官网免费下载
· 每个工程约 1MB × 41 个工程 = 41MB 重复
· 且不是"我写的代码"

→ 仓库只保留我写的部分（User/Hardware/System）
```

## 标准库下载

```
STM32F10x Standard Peripheral Library
https://www.st.com/en/embedded-software/stsw-stm32054.html
```

---

> 这样设计的目的：让仓库只包含**我真正写过的代码**，
> 方便查看和评审，而不是被官方库文件淹没。
