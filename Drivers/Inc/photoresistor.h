/**
 * @file    photoresistor.h
 * @brief   光敏电阻(GL5528)驱动 - ADC采集 + 滑动滤波 + 标定转换
 * @note    ADC1 CH4 (PA4), 12位分辨率
 *          外接10kΩ固定电阻串联分压
 */
#ifndef __PHOTORESISTOR_H
#define __PHOTORESISTOR_H

#include "main.h"

/* 标定点数量 */
#define LUT_SIZE        11

/* 标定查找表: ADC值 -> Lux值 */
typedef struct {
    uint16_t adc_val;   /* ADC原始值 0~4095 */
    uint16_t lux_val;   /* 对应光照强度 (Lux) */
} Light_LUT_Entry_t;

/**
 * @brief  初始化光敏电阻ADC采集
 * @note   配置ADC1 CH4, 12位, 软件触发
 */
void light_init(void);

/**
 * @brief  读取ADC原始值 (单次)
 * @return ADC值 (0~4095)
 */
uint16_t light_read_raw(void);

/**
 * @brief  滑动窗口滤波
 * @param  raw: 当前ADC原始值
 * @return 滤波后的ADC均值
 * @note   窗口大小 = ADC_FILTER_WINDOW (10次)
 */
uint16_t light_filter(uint16_t raw);

/**
 * @brief  ADC值转换为Lux (分段线性插值)
 * @param  adc_val: 滤波后的ADC值
 * @return 光照强度 (Lux)
 */
uint16_t light_adc_to_lux(uint16_t adc_val);

/**
 * @brief  检查数据是否有异常跳变
 * @param  filtered: 当前滤波值
 * @param  prev: 上一次输出值
 * @return 1=异常跳变(偏差>30%), 0=正常
 */
uint8_t light_check_deviation(uint16_t filtered, uint16_t prev);

#endif /* __PHOTORESISTOR_H */
