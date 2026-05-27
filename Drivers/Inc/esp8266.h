/**
 * @file    esp8266.h
 * @brief   ESP8266-01S WiFi模块驱动 - AT指令集
 * @note    USART3通信: PB10(TX), PB11(RX), 115200bps
 *          Station模式, TCP客户端
 */
#ifndef __ESP8266_H
#define __ESP8266_H

#include "main.h"

/* WiFi配置 (根据实际环境修改) */
#define WIFI_SSID       "Nanchang_Jiaotong"
#define WIFI_PASSWORD   "12345678"
#define TCP_SERVER_IP   "192.168.1.100"
#define TCP_SERVER_PORT 8080

/* ESP8266状态枚举 */
typedef enum {
    ESP_STATE_INIT      = 0,  /* 初始化中 */
    ESP_STATE_READY,           /* AT就绪 */
    ESP_STATE_WIFI_CONNECTING, /* 连接WiFi中 */
    ESP_STATE_WIFI_CONNECTED,  /* WiFi已连接 */
    ESP_STATE_TCP_CONNECTING,  /* 连接TCP中 */
    ESP_STATE_TCP_CONNECTED,   /* TCP已连接 (可收发数据) */
    ESP_STATE_ERROR             /* 错误状态 */
} ESP8266_State_t;

/**
 * @brief  初始化ESP8266
 * @note   硬件复位, 配置USART3, 发送AT测试
 */
void esp8266_init(void);

/**
 * @brief  硬件复位ESP8266
 * @note   RST拉低100ms后拉高, 等待500ms就绪
 */
void esp8266_hardware_reset(void);

/**
 * @brief  发送AT指令并等待应答
 * @param  cmd: AT指令字符串 (不含\r\n)
 * @param  expected: 期望的应答关键字
 * @param  timeout_ms: 超时时间 (ms)
 * @return 0=成功, 1=超时, 2=应答不匹配
 */
uint8_t esp8266_send_at_cmd(const char *cmd, const char *expected, uint32_t timeout_ms);

/**
 * @brief  连接WiFi (完整流程)
 * @note   AT+CWMODE=1 -> AT+CWJAP -> AT+CIPSTART
 * @return 0=成功, 非0=失败 (见故障代码)
 */
uint8_t esp8266_connect_wifi(void);

/**
 * @brief  发送JSON数据到服务器
 * @param  json_str: JSON字符串
 * @return 0=成功, 非0=失败
 */
uint8_t esp8266_send_data(const char *json_str);

/**
 * @brief  发送心跳包检查连接
 * @note   AT+CIPSTATUS
 * @return 0=连接正常, 非0=断开
 */
uint8_t esp8266_check_connection(void);

/**
 * @brief  断开TCP连接并重新连接WiFi
 * @return 0=成功
 */
uint8_t esp8266_reconnect(void);

/**
 * @brief  获取当前模块状态
 */
ESP8266_State_t esp8266_get_state(void);

/**
 * @brief  降级为本地模式 (禁用WiFi发送)
 */
void esp8266_local_mode(void);

#endif /* __ESP8266_H */
