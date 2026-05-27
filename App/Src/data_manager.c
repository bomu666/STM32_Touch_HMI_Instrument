/**
 * @file    data_manager.c
 * @brief   数据管理模块实现 - JSON封装, 显示格式化, 数据校验
 */

#include "data_manager.h"
#include <stdio.h>
#include <string.h>

uint16_t data_to_json(const SensorData_t *data, char *json_buf, uint16_t buf_size)
{
    if (data == NULL || json_buf == NULL || buf_size == 0) return 0;

    int len = snprintf(json_buf, buf_size,
        "{\"temp\":%.1f,\"humi\":%.1f,\"light\":%u}",
        data->temperature,
        data->humidity,
        data->light_lux);

    return (len > 0 && len < buf_size) ? (uint16_t)len : 0;
}

void data_to_display(const SensorData_t *data, char *display_buf, uint16_t buf_size)
{
    if (data == NULL || display_buf == NULL || buf_size == 0) return;

    snprintf(display_buf, buf_size,
        "T:%.1f C  H:%.1f %%  L:%u Lux%s",
        data->temperature,
        data->humidity,
        data->light_lux,
        data->data_valid ? "" : " (?)");
}

uint8_t data_validate(const SensorData_t *data)
{
    if (data == NULL) return 0;

    /* 温度范围: 0~50°C (DHT11量程) */
    if (data->temperature < 0.0f || data->temperature > 50.0f) {
        return 0;
    }

    /* 湿度范围: 20~90% RH (DHT11量程) */
    if (data->humidity < 20.0f || data->humidity > 90.0f) {
        return 0;
    }

    /* 光照范围: 0~65535 Lux */
    if (data->light_lux > 65535) {
        return 0;
    }

    return 1;
}
