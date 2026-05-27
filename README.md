# 基于STM32的触摸屏人机交互实验仪器设计

南昌交通学院 电子信息工程专业 2026届毕业设计

## 项目概述

本设计以STM32F103C8T6微控制器为主控芯片，搭配4.3英寸电容触摸屏（淘晶驰TC43-01），构建一个集数据采集、图形化交互、通信存储于一体的智能实验教学平台。

## 硬件配置

| 模块 | 型号/参数 | 接口 | 引脚 |
|------|----------|------|------|
| 主控 | STM32F103C8T6 (72MHz, 64KB Flash, 20KB SRAM) | - | - |
| 触摸屏 | 淘晶驰TC43-01 (4.3", 480×272) | USART1 | PA9(TX), PA10(RX) |
| 触摸面板 | I2C电容触摸 | I2C1 | PB6(SCL), PB7(SDA) |
| 背光 | PWM调光 | TIM3 CH3 | PB0 |
| 光敏传感器 | GL5528 + 10kΩ分压 | ADC1 CH4 | PA4 |
| 温湿度传感器 | DHT11 (单总线) | GPIO | PA7 |
| 电机驱动 | CC1508A H桥 | TIM4 CH4 PWM | PB8(方向), PB9(PWM) |
| WiFi模块 | ESP8266-01S | USART3 | PB10(TX), PB11(RX) |
| 调试接口 | SWD | - | PA13(SWDIO), PA14(SWCLK) |

## 软件架构

```
┌─────────────────────────────────────┐
│            应用层 (App)              │
│  Task_Touch  Task_Sensor  Task_Display│
│  Task_WiFi   Task_Fault              │
│  fault_diagnosis  data_manager       │
├─────────────────────────────────────┤
│          中间件 (Middleware)          │
│         FreeRTOS v10.x               │
├─────────────────────────────────────┤
│           驱动层 (Drivers)            │
│  dht11  photoresistor  motor         │
│  esp8266  touch_screen               │
├─────────────────────────────────────┤
│          HAL库 (STM32Cube)            │
│  GPIO  USART  I2C  ADC  TIM  DMA     │
└─────────────────────────────────────┘
```

## 任务优先级

| 任务 | 优先级 | 栈大小 | 周期 | 功能 |
|------|--------|--------|------|------|
| Task_Touch | 3 (最高) | 512 | 事件驱动 | 触摸屏通信 |
| Task_Sensor | 2 | 256 | 100ms | 传感器采集 |
| Task_Display | 2 | 512 | 200ms | 界面刷新 |
| Task_WiFi | 1 | 512 | 事件驱动+5s心跳 | WiFi数据发送 |
| Task_Fault | 1 | 256 | 500ms | 故障巡检 |

## 编译环境

- IDE: Keil MDK v5.38
- HAL库: STM32CubeF1 v1.8.x
- RTOS: FreeRTOS v10.4.3
- 编译器: ARM Compiler 6 (AC6)

## 目录结构

```
STM32_Touch_HMI_Instrument/
├── Core/                   核心文件
│   ├── Inc/
│   │   ├── main.h                 主头文件 (引脚/结构体/队列声明)
│   │   ├── FreeRTOSConfig.h       FreeRTOS配置 (10KB堆, 抢占式)
│   │   └── stm32f1xx_hal_conf.h   HAL库模块配置
│   ├── Src/
│   │   ├── main.c                 主程序 (时钟/初始化/自检/任务创建)
│   │   ├── stm32f1xx_it.c         中断服务程序 (USART/SysTick/DMA)
│   │   └── system_stm32f1xx.c     CMSIS系统初始化
│   └── startup_stm32f103xb.s      Cortex-M3启动文件 (向量表)
├── Drivers/                外设驱动
│   ├── Inc/
│   │   ├── dht11.h                DHT11温湿度传感器
│   │   ├── photoresistor.h        GL5528光敏电阻 + ADC
│   │   ├── motor.h                CC1508A H桥电机驱动
│   │   ├── esp8266.h              ESP8266-01S WiFi模块
│   │   └── touch_screen.h         淘晶驰TC43-01串口屏
│   └── Src/                       (对应.c实现文件)
├── App/                    应用层
│   ├── Inc/
│   │   ├── app_tasks.h            5个FreeRTOS任务声明
│   │   ├── fault_diagnosis.h      故障诊断系统 (位标志+自恢复)
│   │   └── data_manager.h        JSON封装 + 数据校验
│   └── Src/                       (对应.c实现文件)
├── Middleware/             中间件
│   └── FreeRTOS/          FreeRTOS v10.4.3源码 (需从官网下载拷贝)
├── M-D-K-ARM/             Keil MDK工程
│   └── STM32_Touch_HMI.uvprojx    Keil项目文件 (AC6编译器)
├── GUI/tc43_ui/           触摸屏UI
│   └── ui_config.md               UI界面配置 & 通信协议
├── Hardware/              硬件设计
│   └── schematic_notes.md         电路模块设计说明
├── Docs/                  文档
│   └── pin_assignment.md          引脚分配 & 电源分配
└── README.md              本文件
```

## 快速开始

### 1. 获取依赖包
- **STM32CubeF1**: 从 [STM32CubeF1](https://github.com/STMicroelectronics/STM32CubeF1) 获取HAL库驱动文件
- **FreeRTOS**: 从 [FreeRTOS](https://github.com/FreeRTOS/FreeRTOS-Kernel) 下载 v10.4.3 内核源码

### 2. 文件准备
1. 将STM32CubeF1的 `Drivers/STM32F1xx_HAL_Driver/Src/` 下所需源文件拷贝到Keil工程:
   - `stm32f1xx_hal.c`, `stm32f1xx_hal_rcc.c`, `stm32f1xx_hal_gpio.c`
   - `stm32f1xx_hal_uart.c`, `stm32f1xx_hal_dma.c`, `stm32f1xx_hal_i2c.c`
   - `stm32f1xx_hal_adc.c`, `stm32f1xx_hal_tim.c`, `stm32f1xx_hal_cortex.c`
   - `stm32f1xx_hal_flash.c`, `stm32f1xx_hal_pwr.c`
2. 将FreeRTOS内核文件拷贝到 `Middleware/FreeRTOS/`:
   - `*.c` 源文件 (tasks.c, queue.c, list.c, timers.c 等)
   - `include/` 头文件目录
   - `portable/RVDS/ARM_CM3/port.c` 和 `portmacro.h`
   - `portable/MemMang/heap_4.c`
3. 使用STM32CubeMX生成USART/I2C/ADC/TIM外设初始化代码, 合并到 `Peripheral_Init()` 中

### 3. 编译下载
1. 打开 `M-D-K-ARM/STM32_Touch_HMI.uvprojx` (Keil MDK v5.38+)
2. 确保编译器为 ARM Compiler 6 (AC6)
3. 编译工程 (F7) -> 下载 (F8) 到 STM32F103C8T6
4. 触摸屏上电后将显示主界面 (Page 0x00)

## 故障代码

| 代码 | 含义 | 触发条件 |
|------|------|---------|
| E01 | 触摸屏通信超时 | 连续100ms未收到触摸屏应答 |
| E02 | ADC采集故障 | 连续3次ADC转换超时 |
| E03 | DHT11传感器故障 | 连续3次DHT11读取校验错误 |
| E04 | WiFi连接故障 | AT指令重试3次失败 |
| E05 | WiFi发送故障 | 数据发送重试3次失败 |
| E06 | 传感器数据异常跳变 | 滤波值偏差>30%连续3次 |
