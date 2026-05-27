/**
 * @file    fault_diagnosis.h
 * @brief   故障诊断与报警模块
 * @note    故障类型:
 *          0x01: 触摸屏通信超时
 *          0x02: ADC采集故障
 *          0x03: DHT11传感器故障
 *          0x04: WiFi连接故障
 *          0x05: WiFi发送故障
 *          0x06: 传感器数据异常跳变
 */
#ifndef __FAULT_DIAGNOSIS_H
#define __FAULT_DIAGNOSIS_H

#include "main.h"

/**
 * @brief  故障诊断模块初始化
 */
void fault_init(void);

/**
 * @brief  置位故障标志
 * @param  fault_code: 故障代码
 */
void fault_set(uint8_t fault_code);

/**
 * @brief  清除指定故障标志
 * @param  fault_code: 故障代码
 */
void fault_clear(uint8_t fault_code);

/**
 * @brief  检查是否有未恢复的故障
 * @return 当前故障代码 (0=无故障)
 */
uint8_t fault_get_current(void);

/**
 * @brief  获取故障对应的文字描述
 * @param  fault_code: 故障代码
 * @return 故障描述字符串
 */
const char *fault_get_description(uint8_t fault_code);

/**
 * @brief  触发声光报警
 * @note   蜂鸣器响 + 红灯亮
 */
void fault_alarm_on(void);

/**
 * @brief  关闭声光报警
 */
void fault_alarm_off(void);

/**
 * @brief  故障恢复检测
 * @note   检查各模块状态, 连续3次巡检正常则恢复
 * @return 0=未恢复, 1=已恢复
 */
uint8_t fault_check_recovery(void);

#endif /* __FAULT_DIAGNOSIS_H */
