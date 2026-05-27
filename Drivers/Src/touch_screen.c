/**
 * @file    touch_screen.c
 * @brief   淘晶驰TC43-01 4.3寸串口触摸屏驱动实现
 * @note    USART1: 115200bps, 8N1 (指令和数据通信)
 *          I2C1: 100kHz (触摸坐标 - 部分屏幕型号支持)
 *          PB0: TIM3 CH3 PWM 背光控制
 *          PB1: 硬件复位
 * @note    指令帧格式: 0x5A 0xA5 [长度] [指令码] [数据...] [校验和]
 */

#include "touch_screen.h"
#include <string.h>

/* 串口屏指令帧接收缓冲区 */
static uint8_t ts_rx_buf[UART_RX_BUF_SIZE];

/* 屏幕应答标志 */
static volatile uint8_t ts_response_flag = 0;

void touch_screen_reset(void)
{
    HAL_GPIO_WritePin(TOUCH_RST_PORT, TOUCH_RST_PIN, GPIO_PIN_RESET);
    vTaskDelay(pdMS_TO_TICKS(100));
    HAL_GPIO_WritePin(TOUCH_RST_PORT, TOUCH_RST_PIN, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(500)); /* 等待屏幕启动 */
}

void touch_screen_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    /* PA9(TX), PA10(RX): USART1 复用推挽 */
    GPIO_InitTypeDef gpio = {0};
    gpio.Mode  = GPIO_MODE_AF_PP;
    gpio.Pull  = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    gpio.Pin = TOUCH_TX_PIN;
    HAL_GPIO_Init(TOUCH_TX_PORT, &gpio);
    gpio.Pin = TOUCH_RX_PIN;
    HAL_GPIO_Init(TOUCH_RX_PORT, &gpio);

    /* PB6(SCL), PB7(SDA): I2C1 开漏 */
    gpio.Mode  = GPIO_MODE_AF_OD;
    gpio.Pull  = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    gpio.Pin = TOUCH_I2C_SCL_PIN;
    HAL_GPIO_Init(TOUCH_I2C_SCL_PORT, &gpio);
    gpio.Pin = TOUCH_I2C_SDA_PIN;
    HAL_GPIO_Init(TOUCH_I2C_SDA_PORT, &gpio);

    /* PB0: TIM3 CH3 背光PWM */
    gpio.Mode  = GPIO_MODE_AF_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    gpio.Pin = TOUCH_BLK_PIN;
    HAL_GPIO_Init(TOUCH_BLK_PORT, &gpio);

    /* 硬件复位 */
    touch_screen_reset();
}

uint8_t touch_screen_handshake(void)
{
    /* 发送握手帧: 0x5A 0xA5 0x01 0xFF 0x00 */
    uint8_t handshake[] = {0x5A, 0xA5, 0x01, 0xFF, 0x00};
    HAL_UART_Transmit(&huart1, handshake, sizeof(handshake), 100);

    /* 等待应答 (超时500ms) */
    TickType_t start = xTaskGetTickCount();
    while ((xTaskGetTickCount() - start) < pdMS_TO_TICKS(500)) {
        if (ts_response_flag) {
            ts_response_flag = 0;
            return 0; /* 握手成功 */
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return 1; /* 握手超时 */
}

void touch_screen_send_frame(const TS_Frame_t *frame)
{
    uint8_t buf[64];
    uint8_t idx = 0;
    uint8_t checksum = 0;

    buf[idx++] = frame->header[0];  /* 0x5A */
    buf[idx++] = frame->header[1];  /* 0xA5 */
    buf[idx++] = frame->length;
    buf[idx++] = frame->cmd;

    for (uint8_t i = 0; i < frame->length; i++) {
        buf[idx++] = frame->data[i];
    }

    /* 计算校验和: 除帧头外的所有字节之和取低8位 */
    for (uint8_t i = 2; i < idx; i++) {
        checksum += buf[i];
    }
    buf[idx++] = (uint8_t)(~checksum + 1); /* 补码校验 */

    HAL_UART_Transmit(&huart1, buf, idx, 100);
}

uint8_t touch_screen_parse_frame(const uint8_t *buf, uint16_t len,
                                  TS_Frame_t *frame)
{
    if (buf == NULL || frame == NULL || len < 5) return 1;

    /* 帧头校验 */
    if (buf[0] != 0x5A || buf[1] != 0xA5) {
        return 1; /* 帧头错误, 丢弃 */
    }

    frame->header[0] = buf[0];
    frame->header[1] = buf[1];
    frame->length    = buf[2];
    frame->cmd       = buf[3];

    for (uint8_t i = 0; i < frame->length && i < 32; i++) {
        frame->data[i] = buf[4 + i];
    }

    frame->checksum = buf[4 + frame->length];

    return 0;
}

void touch_screen_update_value(uint8_t widget_id, float value)
{
    TS_Frame_t frame;
    frame.header[0] = 0x5A;
    frame.header[1] = 0xA5;
    frame.length    = 6;  /* 控件ID(1) + 浮点值(4) + 类型(1) */
    frame.cmd       = 0x10; /* 更新数值控件 */
    frame.data[0]   = widget_id;

    /* 浮点数转为4字节 (小端) */
    uint8_t *p = (uint8_t *)&value;
    for (uint8_t i = 0; i < 4; i++) {
        frame.data[1 + i] = p[i];
    }
    frame.data[5] = 0x01; /* 类型: float */

    touch_screen_send_frame(&frame);
}

void touch_screen_update_text(uint8_t widget_id, const char *text)
{
    TS_Frame_t frame;
    frame.header[0] = 0x5A;
    frame.header[1] = 0xA5;
    frame.cmd       = 0x11; /* 更新文本控件 */

    uint8_t len = (uint8_t)strlen(text);
    if (len > 30) len = 30;
    frame.length = len + 1;

    frame.data[0] = widget_id;
    for (uint8_t i = 0; i < len; i++) {
        frame.data[1 + i] = (uint8_t)text[i];
    }

    touch_screen_send_frame(&frame);
}

void touch_screen_update_status(uint8_t widget_id, uint8_t state)
{
    TS_Frame_t frame;
    frame.header[0] = 0x5A;
    frame.header[1] = 0xA5;
    frame.length    = 2;
    frame.cmd       = 0x12; /* 更新状态控件 */
    frame.data[0]   = widget_id;
    frame.data[1]   = state; /* 0=OFF, 1=ON */

    touch_screen_send_frame(&frame);
}

void touch_screen_set_backlight(uint8_t brightness)
{
    if (brightness > 100) brightness = 100;

    /* TIM3 CH3 PWM占空比 */
    uint32_t ccr = (uint32_t)brightness * 999 / 100;
    __HAL_TIM_SET_COMPARE(&htim3, TOUCH_BLK_TIM_CH, ccr);
}

void touch_screen_switch_page(uint8_t page_id)
{
    TS_Frame_t frame;
    frame.header[0] = 0x5A;
    frame.header[1] = 0xA5;
    frame.length    = 1;
    frame.cmd       = 0x20; /* 页面切换指令 */
    frame.data[0]   = page_id;

    touch_screen_send_frame(&frame);

    g_SysState.system_page = page_id;
}
