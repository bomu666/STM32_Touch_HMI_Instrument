/**
 * @file    main.h
 * @brief   基于STM32的触摸屏人机交互实验仪器 - 主头文件
 * @author  N.C.J.T
 * @date    2026-05
 */
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes */
#include "stm32f1xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"

/* ======================== 硬件引脚定义 ======================== */

/* 触摸屏 - USART1 */
#define TOUCH_USART             USART1
#define TOUCH_USART_BAUD        115200
#define TOUCH_TX_PORT           GPIOA
#define TOUCH_TX_PIN            GPIO_PIN_9
#define TOUCH_RX_PORT           GPIOA
#define TOUCH_RX_PIN            GPIO_PIN_10
#define TOUCH_RST_PORT          GPIOB
#define TOUCH_RST_PIN           GPIO_PIN_1
#define TOUCH_BLK_PORT          GPIOB
#define TOUCH_BLK_PIN           GPIO_PIN_0
#define TOUCH_BLK_TIM           TIM3
#define TOUCH_BLK_TIM_CH        TIM_CHANNEL_3

/* 触摸面板 I2C */
#define TOUCH_I2C               I2C1
#define TOUCH_I2C_SCL_PORT      GPIOB
#define TOUCH_I2C_SCL_PIN       GPIO_PIN_6
#define TOUCH_I2C_SDA_PORT      GPIOB
#define TOUCH_I2C_SDA_PIN       GPIO_PIN_7

/* DHT11 温湿度传感器 - One-Wire, PA7 */
#define DHT11_PORT              GPIOA
#define DHT11_PIN               GPIO_PIN_7

/* 光敏电阻 - ADC1 CH4, PA4 */
#define LIGHT_ADC               ADC1
#define LIGHT_ADC_CH            ADC_CHANNEL_4
#define LIGHT_ADC_PORT          GPIOA
#define LIGHT_ADC_PIN           GPIO_PIN_4

/* 直流电机驱动 - CC1508A */
#define MOTOR_INA_PORT          GPIOB
#define MOTOR_INA_PIN           GPIO_PIN_9    /* PB9: PWM控制, TIM4_CH4 */
#define MOTOR_INC_PORT          GPIOB
#define MOTOR_INC_PIN           GPIO_PIN_8    /* PB8: 方向控制 */
#define MOTOR_PWM_TIM           TIM4
#define MOTOR_PWM_TIM_CH        TIM_CHANNEL_4
#define MOTOR_PWM_FREQ          1000          /* 1kHz */
#define MOTOR_PWM_ARR           7199          /* 72MHz / 1000Hz - 1 */

/* ESP8266 WiFi模块 - USART3 */
#define ESP_USART               USART3
#define ESP_USART_BAUD          115200
#define ESP_TX_PORT             GPIOB
#define ESP_TX_PIN              GPIO_PIN_10
#define ESP_RX_PORT             GPIOB
#define ESP_RX_PIN              GPIO_PIN_11
#define ESP_RST_PORT            GPIOB
#define ESP_RST_PIN             GPIO_PIN_12
#define ESP_CHPD_PORT           GPIOB
#define ESP_CHPD_PIN            GPIO_PIN_13

/* LED 指示灯 */
#define LED_FAULT_PORT          GPIOC
#define LED_FAULT_PIN           GPIO_PIN_13
#define LED_WIFI_PORT           GPIOC
#define LED_WIFI_PIN            GPIO_PIN_14

/* 蜂鸣器 */
#define BUZZER_PORT             GPIOC
#define BUZZER_PIN              GPIO_PIN_15

/* ======================== 系统参数宏 ======================== */

/* 任务优先级 */
#define PRIO_TOUCH              3   /* 触摸屏通信 - 最高 */
#define PRIO_SENSOR             2   /* 传感器采集 */
#define PRIO_DISPLAY            2   /* 界面刷新 */
#define PRIO_WIFI               1   /* WiFi通信 */
#define PRIO_FAULT              1   /* 故障检测 */

/* 任务栈大小 (字) */
#define STACK_TOUCH             512
#define STACK_SENSOR            256
#define STACK_DISPLAY           512
#define STACK_WIFI              512
#define STACK_FAULT             256

/* 采样与定时 */
#define SENSOR_PERIOD_MS        100   /* 传感器采样周期 */
#define DISPLAY_PERIOD_MS       200   /* 界面刷新周期 */
#define FAULT_CHECK_PERIOD_MS   500   /* 故障巡检周期 */
#define TOUCH_TIMEOUT_MS        100   /* 触摸响应超时 */
#define WIFI_HEARTBEAT_S        5     /* WiFi心跳间隔 */

/* 数据缓冲 */
#define ADC_FILTER_WINDOW       10    /* 滑动滤波窗口大小 */
#define ADC_MAX_DEVIATION       30    /* 最大允许偏差 (百分比) */
#define MAX_RETRY_COUNT         3     /* 最大重试次数 */
#define UART_RX_BUF_SIZE        256   /* 串口接收缓冲区 */

/* 故障代码 */
#define FAULT_NONE              0x00
#define FAULT_TOUCH_TIMEOUT     0x01
#define FAULT_ADC_ERROR         0x02
#define FAULT_DHT11_ERROR       0x03
#define FAULT_WIFI_ERROR        0x04
#define FAULT_WIFI_SEND_ERROR   0x05
#define FAULT_SENSOR_DEVIATION  0x06

/* ======================== 全局结构体 ======================== */

/** 系统状态结构体 */
typedef struct {
    uint8_t led_status;         /* LED状态: 0=关闭, 1=开启 */
    uint8_t heater_status;      /* 加热器状态 */
    uint8_t fan_status;         /* 风扇状态 */
    uint8_t fault_code;         /* 当前故障代码 */
    uint8_t wifi_connected;     /* WiFi连接状态 */
    uint8_t system_page;        /* 当前界面页面ID */
} SystemState_t;

/** 传感器数据结构体 */
typedef struct {
    float temperature;          /* 温度 (°C) */
    float humidity;             /* 湿度 (%RH) */
    uint16_t light_lux;         /* 光照强度 (Lux) */
    uint8_t data_valid;         /* 数据有效标志 */
} SensorData_t;

/* ======================== 全局变量声明 ======================== */
extern SystemState_t g_SysState;
extern SensorData_t  g_SensorData;

/* ======================== 消息队列句柄 ======================== */
extern QueueHandle_t xQueueSensorData;  /* 传感器数据 -> 显示/WiFi任务 */
extern QueueHandle_t xQueueTouchCmd;    /* 触摸指令 -> 应用逻辑 */
extern QueueHandle_t xQueueMotorCmd;    /* 电机控制命令 */
extern QueueHandle_t xQueueFaultEvent;  /* 故障事件 */

/* 信号量 */
extern SemaphoreHandle_t xSemUART1_RX; /* USART1接收完成 */
extern SemaphoreHandle_t xSemUART3_RX; /* USART3接收完成 */
extern SemaphoreHandle_t xSemI2C_Ready;/* I2C就绪 */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
