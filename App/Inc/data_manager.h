/**
 * @file    data_manager.h
 * @brief   数据管理模块 - 数据封装、缓存、序列化
 */
#ifndef __DATA_MANAGER_H
#define __DATA_MANAGER_H

#include "main.h"

/**
 * @brief  将传感器数据封装为JSON字符串
 * @param  data: 传感器数据指针
 * @param  json_buf: 输出缓冲区
 * @param  buf_size: 缓冲区大小
 * @return JSON字符串长度 (0=失败)
 */
uint16_t data_to_json(const SensorData_t *data, char *json_buf, uint16_t buf_size);

/**
 * @brief  将传感器数据格式化为屏幕显示字符串
 * @param  data: 传感器数据指针
 * @param  display_buf: 输出缓冲区
 * @param  buf_size: 缓冲区大小
 */
void data_to_display(const SensorData_t *data, char *display_buf, uint16_t buf_size);

/**
 * @brief  数据有效性校验
 * @param  data: 传感器数据指针
 * @return 1=有效, 0=无效 (温度>50°C或湿度>90%等异常)
 */
uint8_t data_validate(const SensorData_t *data);

#endif /* __DATA_MANAGER_H */
