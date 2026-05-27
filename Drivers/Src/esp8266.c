/**
 * @file    esp8266.c
 * @brief   ESP8266-01S WiFi模块驱动实现
 * @note    USART3 (PB10=TX, PB11=RX), 115200bps, 8N1
 *          使用AT指令集进行WiFi连接和数据收发
 */

#include "esp8266.h"
#include <stdio.h>
#include <string.h>

static ESP8266_State_t esp_state = ESP_STATE_INIT;
static uint8_t esp_rx_buf[UART_RX_BUF_SIZE];

/* AT指令应答缓冲 */
static char at_response[256];
static volatile uint8_t at_response_ready = 0;

void esp8266_hardware_reset(void)
{
    /* RST拉低100ms -> 拉高 */
    HAL_GPIO_WritePin(ESP_RST_PORT, ESP_RST_PIN, GPIO_PIN_RESET);
    vTaskDelay(pdMS_TO_TICKS(100));
    HAL_GPIO_WritePin(ESP_RST_PORT, ESP_RST_PIN, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(500));  /* 等待模块就绪 */

    /* 使能CH_PD */
    HAL_GPIO_WritePin(ESP_CHPD_PORT, ESP_CHPD_PIN, GPIO_PIN_SET);

    esp_state = ESP_STATE_INIT;
}

void esp8266_init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_USART3_CLK_ENABLE();

    /* PB10(TX), PB11(RX) 复用推挽 */
    GPIO_InitTypeDef gpio = {0};
    gpio.Mode  = GPIO_MODE_AF_PP;
    gpio.Pull  = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    gpio.Pin = ESP_TX_PIN;
    HAL_GPIO_Init(ESP_TX_PORT, &gpio);
    gpio.Pin = ESP_RX_PIN;
    HAL_GPIO_Init(ESP_RX_PORT, &gpio);

    /* RST和CH_PD控制引脚 */
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;

    gpio.Pin = ESP_RST_PIN;
    HAL_GPIO_Init(ESP_RST_PORT, &gpio);
    gpio.Pin = ESP_CHPD_PIN;
    HAL_GPIO_Init(ESP_CHPD_PORT, &gpio);

    esp8266_hardware_reset();
}

uint8_t esp8266_send_at_cmd(const char *cmd, const char *expected,
                             uint32_t timeout_ms)
{
    char send_buf[128];
    uint8_t ret = 0;

    /* 构造AT指令: cmd + \r\n */
    snprintf(send_buf, sizeof(send_buf), "%s\r\n", cmd);

    /* 通过USART3发送 */
    HAL_UART_Transmit(&huart3, (uint8_t *)send_buf,
                      strlen(send_buf), 100);

    /* 等待应答 */
    TickType_t start_tick = xTaskGetTickCount();
    while ((xTaskGetTickCount() - start_tick) < pdMS_TO_TICKS(timeout_ms)) {
        if (at_response_ready) {
            at_response_ready = 0;
            if (strstr(at_response, expected) != NULL) {
                ret = 0; /* 匹配成功 */
                break;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    if (ret != 0) {
        ret = 1; /* 超时 */
    }
    return ret;
}

uint8_t esp8266_connect_wifi(void)
{
    uint8_t ret;

    /* 步骤1: 测试AT通信 */
    ret = esp8266_send_at_cmd("AT", "OK", 2000);
    if (ret != 0) return FAULT_WIFI_ERROR;
    esp_state = ESP_STATE_READY;

    /* 步骤2: 设置Station模式 */
    ret = esp8266_send_at_cmd("AT+CWMODE=1", "OK", 2000);
    if (ret != 0) return FAULT_WIFI_ERROR;
    esp_state = ESP_STATE_WIFI_CONNECTING;

    /* 步骤3: 连接WiFi */
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"",
             WIFI_SSID, WIFI_PASSWORD);
    ret = esp8266_send_at_cmd(cmd, "WIFI GOT IP", 10000);
    if (ret != 0) return FAULT_WIFI_ERROR;
    esp_state = ESP_STATE_WIFI_CONNECTED;

    /* 步骤4: 建立TCP连接 */
    snprintf(cmd, sizeof(cmd), "AT+CIPSTART=\"TCP\",\"%s\",%d",
             TCP_SERVER_IP, TCP_SERVER_PORT);
    ret = esp8266_send_at_cmd(cmd, "CONNECT", 5000);
    if (ret != 0) return FAULT_WIFI_ERROR;
    esp_state = ESP_STATE_TCP_CONNECTED;

    /* WiFi连接成功: LED常亮 */
    HAL_GPIO_WritePin(LED_WIFI_PORT, LED_WIFI_PIN, GPIO_PIN_RESET);

    return 0;
}

uint8_t esp8266_send_data(const char *json_str)
{
    if (esp_state != ESP_STATE_TCP_CONNECTED) return FAULT_WIFI_ERROR;

    char cmd[256];
    uint8_t ret;

    /* AT+CIPSEND=<长度> */
    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%u",
             (unsigned int)strlen(json_str));
    ret = esp8266_send_at_cmd(cmd, ">", 2000);
    if (ret != 0) return FAULT_WIFI_SEND_ERROR;

    /* 发送JSON数据 */
    HAL_UART_Transmit(&huart3, (uint8_t *)json_str,
                      strlen(json_str), 500);

    /* 等待SEND OK */
    ret = esp8266_send_at_cmd("", "SEND OK", 3000);
    if (ret != 0) return FAULT_WIFI_SEND_ERROR;

    return 0;
}

uint8_t esp8266_check_connection(void)
{
    return esp8266_send_at_cmd("AT+CIPSTATUS", "STATUS:3", 2000);
}

uint8_t esp8266_reconnect(void)
{
    /* 断开TCP */
    esp8266_send_at_cmd("AT+CIPCLOSE", "CLOSED", 2000);

    /* 重连AP */
    vTaskDelay(pdMS_TO_TICKS(2000));
    return esp8266_connect_wifi();
}

ESP8266_State_t esp8266_get_state(void)
{
    return esp_state;
}

void esp8266_local_mode(void)
{
    /* 关闭WiFi功能, 系统继续本地运行 */
    HAL_GPIO_WritePin(LED_WIFI_PORT, LED_WIFI_PIN, GPIO_PIN_SET);
    esp_state = ESP_STATE_ERROR;
}
