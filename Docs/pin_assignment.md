# STM32F103C8T6 引脚分配表

| 引脚 | 功能 | 外设 | 说明 |
|------|------|------|------|
| PA4 | ADC输入 | ADC1_CH4 | 光敏电阻(GL5528)分压信号采集 |
| PA7 | GPIO (开漏) | DHT11 DATA | 温湿度传感器单总线, 4.7kΩ上拉 |
| PA9 | USART1_TX | USART1 | 触摸屏(TC43-01)串口发送 |
| PA10 | USART1_RX | USART1 | 触摸屏(TC43-01)串口接收 |
| PA13 | SWDIO | SWD | 调试接口数据线 |
| PA14 | SWCLK | SWD | 调试接口时钟线 |
| PB0 | TIM3_CH3 | TIM3 PWM | 触摸屏背光控制, 1kHz |
| PB1 | GPIO OUT | - | 触摸屏硬件复位 (低有效) |
| PB6 | I2C1_SCL | I2C1 | 触摸面板触摸坐标 |
| PB7 | I2C1_SDA | I2C1 | 触摸面板触摸坐标 |
| PB8 | GPIO OUT | - | 电机方向控制 (高=正转, 低=反转) |
| PB9 | TIM4_CH4 | TIM4 PWM | 电机启停/调速, 1kHz |
| PB10 | USART3_TX | USART3 | ESP8266-01S WiFi模块发送 |
| PB11 | USART3_RX | USART3 | ESP8266-01S WiFi模块接收 |
| PB12 | GPIO OUT | - | ESP8266复位 (低有效) |
| PB13 | GPIO OUT | - | ESP8266 CH_PD使能 (高有效) |
| PC13 | GPIO OUT | - | 故障指示灯 (低有效) |
| PC14 | GPIO OUT | - | WiFi状态指示灯 (低有效) |
| PC15 | GPIO OUT | - | 蜂鸣器报警 |

## 电源分配

| 电压 | 来源 | 负载 |
|------|------|------|
| 5V | USB或外部电源 | 触摸屏、电机驱动 (CC1508A VIN) |
| 3.3V | AMS1117-3.3 (从5V降压) | STM32、DHT11、ESP8266 |

## 特殊说明

1. **BOOT配置**: BOOT0经10kΩ电阻下拉至GND, BOOT1悬空 (主闪存启动)
2. **外部晶振**: 8MHz无源晶振 + 22pF负载电容×2
3. **复位电路**: NRST: 10kΩ上拉 + 0.1μF对地 + 轻触按键
4. **ADC参考电压**: VDDA经LC滤波 (10μH + 1μF) 后接3.3V
5. **去耦电容**: 每对VDD/VSS: 0.1μF陶瓷 + 10μF钽电容
