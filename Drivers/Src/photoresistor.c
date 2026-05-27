/**
 * @file    photoresistor.c
 * @brief   光敏电阻(GL5528)驱动实现
 * @note    ADC1 CH4 (PA4), 12位分辨率, 软件触发
 *          分压电路: GL5528上端接3.3V, 下端串联10kΩ固定电阻接地
 *          分压点输出接PA4
 *          光照增强→GL5528阻值↓→分压点电压↑→ADC值↑
 */

#include "photoresistor.h"

/* 滑动窗口滤波器 */
static uint16_t filter_window[ADC_FILTER_WINDOW] = {0};
static uint8_t  filter_index = 0;
static uint8_t  filter_filled = 0;

/* 上一次输出的有效值 (用于偏差检测) */
static uint16_t last_valid_value = 0;

/* 标定查找表: GL5528, 10kΩ固定电阻分压, VREF=3.3V */
/* ADC = (4095 * (R_fixed / (R_ldr + R_fixed))) */
/* 实际标定数据需在标准光源下测量, 此处为估算值 */
static const Light_LUT_Entry_t lut[LUT_SIZE] = {
    {   0,    0},   /* 全暗 */
    { 200,    5},
    { 400,   15},
    { 600,   30},
    { 800,   50},
    {1200,  100},
    {1600,  200},
    {2000,  400},
    {2500,  800},
    {3000, 1500},
    {3800, 3000}    /* 强光 */
};

void light_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();

    /* PA4配置为模拟输入 */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin  = LIGHT_ADC_PIN;
    gpio.Mode = GPIO_MODE_ANALOG;
    HAL_GPIO_Init(LIGHT_ADC_PORT, &gpio);

    /* 初始化滑动窗口 */
    for (uint8_t i = 0; i < ADC_FILTER_WINDOW; i++) {
        filter_window[i] = 0;
    }
    filter_index = 0;
    filter_filled = 0;
    last_valid_value = 0;
}

uint16_t light_read_raw(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel      = LIGHT_ADC_CH;
    sConfig.Rank         = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_239CYCLES_5; /* 239.5周期 */

    HAL_ADC_ConfigChannel(LIGHT_ADC, &sConfig);
    HAL_ADC_Start(LIGHT_ADC);
    HAL_ADC_PollForConversion(LIGHT_ADC, 10); /* 超时10ms */

    uint16_t raw = HAL_ADC_GetValue(LIGHT_ADC);
    HAL_ADC_Stop(LIGHT_ADC);

    return raw;
}

uint16_t light_filter(uint16_t raw)
{
    /* 移入新值 */
    filter_window[filter_index] = raw;
    filter_index = (filter_index + 1) % ADC_FILTER_WINDOW;

    if (filter_index == 0) {
        filter_filled = 1;
    }

    /* 计算均值 */
    uint32_t sum = 0;
    uint8_t count = filter_filled ? ADC_FILTER_WINDOW : filter_index;
    if (count == 0) count = 1;

    for (uint8_t i = 0; i < count; i++) {
        sum += filter_window[i];
    }

    return (uint16_t)(sum / count);
}

uint16_t light_adc_to_lux(uint16_t adc_val)
{
    /* 分段线性插值查表 */
    if (adc_val <= lut[0].adc_val) return lut[0].lux_val;
    if (adc_val >= lut[LUT_SIZE - 1].adc_val) return lut[LUT_SIZE - 1].lux_val;

    for (uint8_t i = 0; i < LUT_SIZE - 1; i++) {
        if (adc_val >= lut[i].adc_val && adc_val <= lut[i + 1].adc_val) {
            /* 线性插值 */
            uint32_t adc_range = lut[i + 1].adc_val - lut[i].adc_val;
            uint32_t lux_range = lut[i + 1].lux_val - lut[i].lux_val;
            if (adc_range == 0) return lut[i].lux_val;
            return lut[i].lux_val +
                (uint16_t)((uint32_t)(adc_val - lut[i].adc_val) * lux_range / adc_range);
        }
    }
    return lut[LUT_SIZE - 1].lux_val;
}

uint8_t light_check_deviation(uint16_t filtered, uint16_t prev)
{
    if (prev == 0) return 0; /* 初始状态不检测 */

    uint32_t deviation;
    if (filtered > prev) {
        deviation = (uint32_t)(filtered - prev) * 100 / prev;
    } else {
        deviation = (uint32_t)(prev - filtered) * 100 / prev;
    }

    if (deviation > ADC_MAX_DEVIATION) {
        return 1; /* 偏差超限 */
    }
    last_valid_value = filtered;
    return 0;
}
