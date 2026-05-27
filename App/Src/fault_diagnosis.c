/**
 * @file    fault_diagnosis.c
 * @brief   故障诊断与报警模块实现
 */

#include "fault_diagnosis.h"
#include "touch_screen.h"
#include <string.h>

/* 故障标志位映射 (每一位对应一种故障) */
static uint8_t fault_flags = 0;
#define FLAG_TOUCH_TIMEOUT      (1 << 0)  /* 0x01 */
#define FLAG_ADC_ERROR          (1 << 1)  /* 0x02 */
#define FLAG_DHT11_ERROR        (1 << 2)  /* 0x03 */
#define FLAG_WIFI_ERROR         (1 << 3)  /* 0x04 */
#define FLAG_WIFI_SEND_ERROR    (1 << 4)  /* 0x05 */
#define FLAG_SENSOR_DEVIATION   (1 << 5)  /* 0x06 */

/* 故障描述表 */
static const char *fault_desc[] = {
    [0x01] = "触摸屏通信超时",
    [0x02] = "ADC采集故障",
    [0x03] = "DHT11传感器故障",
    [0x04] = "WiFi连接故障",
    [0x05] = "WiFi发送故障",
    [0x06] = "传感器数据异常跳变"
};

void fault_init(void)
{
    fault_flags = 0;
}

void fault_set(uint8_t fault_code)
{
    if (fault_code == 0) return;

    if (fault_code <= 0x06) {
        fault_flags |= (1 << (fault_code - 1));
    }
}

void fault_clear(uint8_t fault_code)
{
    if (fault_code == 0) return;

    if (fault_code <= 0x06) {
        fault_flags &= ~(1 << (fault_code - 1));
    }

    /* 如果是WiFi故障, 同时清除WiFi发送故障 */
    if (fault_code == FAULT_WIFI_ERROR) {
        fault_flags &= ~FLAG_WIFI_SEND_ERROR;
    }
}

uint8_t fault_get_current(void)
{
    if (fault_flags == 0) return FAULT_NONE;

    /* 返回最高优先级的故障码 */
    for (uint8_t i = 0; i < 6; i++) {
        if (fault_flags & (1 << i)) {
            return i + 1;
        }
    }
    return FAULT_NONE;
}

const char *fault_get_description(uint8_t fault_code)
{
    if (fault_code >= 1 && fault_code <= 0x06) {
        return fault_desc[fault_code];
    }
    return "未知故障";
}

void fault_alarm_on(void)
{
    /* 红灯亮 (低电平驱动) */
    HAL_GPIO_WritePin(LED_FAULT_PORT, LED_FAULT_PIN, GPIO_PIN_RESET);

    /* 蜂鸣器响 */
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
}

void fault_alarm_off(void)
{
    /* 红灯灭 */
    HAL_GPIO_WritePin(LED_FAULT_PORT, LED_FAULT_PIN, GPIO_PIN_SET);

    /* 蜂鸣器停 */
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
}

uint8_t fault_check_recovery(void)
{
    uint8_t recovered = 1;
    uint8_t current  = fault_get_current();

    if (current == FAULT_NONE) return 1;

    /* 根据故障类型检查对应模块 */
    switch (current) {
    case FAULT_TOUCH_TIMEOUT:
        /* 检查触摸屏能否正常握手 */
        recovered = (touch_screen_handshake() == 0);
        break;

    case FAULT_ADC_ERROR:
        /* 检查ADC能否正常读取 */
        recovered = (light_read_raw() > 0);
        break;

    case FAULT_DHT11_ERROR:
        /* 检查DHT11能否正常读取 */
        {
            DHT11_Data_t test_data;
            recovered = (dht11_read(&test_data) == 0);
        }
        break;

    case FAULT_WIFI_ERROR:
    case FAULT_WIFI_SEND_ERROR:
        /* 检查WiFi连接状态 */
        recovered = (esp8266_check_connection() == 0);
        break;

    case FAULT_SENSOR_DEVIATION:
        /* 检查传感器数据是否稳定 (自动恢复) */
        recovered = 1;
        break;

    default:
        recovered = 0;
        break;
    }

    return recovered;
}
