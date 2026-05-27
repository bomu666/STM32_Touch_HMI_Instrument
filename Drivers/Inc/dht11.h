/**
 * @file    dht11.h
 * @brief   DHT11温湿度传感器驱动 - 单总线(One-Wire)协议
 * @note    DATA引脚: PA7, 需4.7kΩ上拉电阻至3.3V
 *          采样间隔: ≥1秒
 */
#ifndef __DHT11_H
#define __DHT11_H

#include "main.h"

/* DHT11数据包结构: 5字节 */
typedef struct {
    uint8_t humi_int;    /* 湿度整数 */
    uint8_t humi_deci;   /* 湿度小数 (DHT11恒为0) */
    uint8_t temp_int;    /* 温度整数 */
    uint8_t temp_deci;   /* 温度小数 (DHT11恒为0) */
    uint8_t checksum;    /* 校验和: 前4字节求和低8位 */
} DHT11_Data_t;

/**
 * @brief  初始化DHT11 - 配置PA7为开漏输出
 */
void dht11_init(void);

/**
 * @brief  读取DHT11温湿度数据
 * @param  data: 输出参数, 存放读取结果
 * @return 0=成功, 1=校验错误, 2=超时
 * @note   单次读取耗时约4ms, 调用间隔须≥1秒
 */
uint8_t dht11_read(DHT11_Data_t *data);

/**
 * @brief  将DHT11原始数据转换为实际温湿度值
 * @param  data: DHT11原始数据
 * @param  temp: 输出温度值 (°C)
 * @param  humi: 输出湿度值 (%RH)
 */
void dht11_convert(const DHT11_Data_t *data, float *temp, float *humi);

#endif /* __DHT11_H */
