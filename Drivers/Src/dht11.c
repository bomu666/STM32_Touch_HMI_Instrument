/**
 * @file    dht11.c
 * @brief   DHT11温湿度传感器驱动实现 - 单总线协议
 * @note    通信时序 (主机发起 -> DHT11应答 -> 40位数据):
 *          1. STM32拉低≥18ms (起始信号)
 *          2. STM32拉高20~40us, 等待DHT11应答
 *          3. DHT11拉低80us + 拉高80us (应答)
 *          4. DHT11连续发送40位数据, 高位在前
 *          5. 每位: 50us低电平开始, 高电平26~28us=0, 70us=1
 *          6. 校验和验证
 */
#include "dht11.h"

/* 微秒级延时 (72MHz, 使用循环实现) */
static void delay_us(uint32_t us)
{
    uint32_t count = us * 8; /* 72MHz / 9 ≈ 8 cycles/us */
    while (count--) {
        __NOP();
    }
}

/** 设置PA7为输出模式 */
static void dht11_pin_output(void)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = DHT11_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_OD;  /* 开漏输出 (需要外部上拉) */
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(DHT11_PORT, &gpio);
}

/** 设置PA7为输入模式 */
static void dht11_pin_input(void)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin  = DHT11_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(DHT11_PORT, &gpio);
}

/** 读取引脚电平 */
static uint8_t dht11_read_pin(void)
{
    return (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET) ? 1 : 0;
}

/** 设置引脚电平 */
static void dht11_write_pin(uint8_t val)
{
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN,
        val ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void dht11_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    dht11_pin_output();
    dht11_write_pin(1);   /* 总线空闲: 高电平 */
}

uint8_t dht11_read(DHT11_Data_t *data)
{
    uint8_t buf[5] = {0};
    uint8_t i, j;

    if (data == NULL) return 2;

    /* ----- 步骤1: 主机发送起始信号 (>18ms低电平) ----- */
    dht11_pin_output();
    dht11_write_pin(0);
    HAL_Delay(20);                    /* 拉低20ms (>18ms即可) */

    /* ----- 步骤2: 主机拉高, 等待DHT11应答 ----- */
    dht11_write_pin(1);
    delay_us(30);                     /* 拉高30us */
    dht11_pin_input();               /* 切换为输入, 释放总线 */

    /* ----- 步骤3: 等待DHT11应答 (低80us + 高80us) ----- */
    /* 等待DHT11拉低 (超时100us) */
    uint32_t timeout = 0;
    while (dht11_read_pin() == 1) {
        if (++timeout > 200) return 2; /* 超时 */
        delay_us(1);
    }
    /* 等待DHT11拉高 (低电平应持续80us) */
    timeout = 0;
    while (dht11_read_pin() == 0) {
        if (++timeout > 200) return 2;
        delay_us(1);
    }
    /* 等待DHT11再次拉低 (高电平应持续80us) */
    timeout = 0;
    while (dht11_read_pin() == 1) {
        if (++timeout > 200) return 2;
        delay_us(1);
    }

    /* ----- 步骤4: 读取40位数据 ----- */
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 8; j++) {
            /* 等待50us低电平开始 */
            timeout = 0;
            while (dht11_read_pin() == 0) {
                if (++timeout > 200) return 2;
                delay_us(1);
            }
            /* 测量高电平持续时间 */
            timeout = 0;
            while (dht11_read_pin() == 1) {
                if (++timeout > 200) return 2;
                delay_us(1);
            }
            /* 26~28us=0, 70us=1, 阈值≈45us */
            buf[i] <<= 1;
            if (timeout > 45) {
                buf[i] |= 0x01;
            }
        }
    }

    /* ----- 步骤5: 校验和验证 ----- */
    data->humi_int  = buf[0];
    data->humi_deci = buf[1];
    data->temp_int  = buf[2];
    data->temp_deci = buf[3];
    data->checksum  = buf[4];

    uint8_t sum = buf[0] + buf[1] + buf[2] + buf[3];
    if (sum != buf[4]) {
        return 1; /* 校验错误 */
    }

    dht11_pin_output();
    dht11_write_pin(1);  /* 释放总线 */
    return 0;
}

void dht11_convert(const DHT11_Data_t *data, float *temp, float *humi)
{
    if (data == NULL || temp == NULL || humi == NULL) return;
    *temp = (float)data->temp_int + (float)data->temp_deci * 0.1f;
    *humi = (float)data->humi_int + (float)data->humi_deci * 0.1f;
}
