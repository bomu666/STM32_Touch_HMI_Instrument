/**
 * @file    app_tasks.h
 * @brief   FreeRTOS应用任务接口
 *
 *          任务概览:
 *          Task_Touch  (优先级3, 栈512) - 触摸屏通信: 接收触摸事件, 发送更新指令
 *          Task_Sensor (优先级2, 栈256) - 传感器采集: DHT11 + ADC, 100ms周期
 *          Task_Display(优先级2, 栈512) - 界面刷新: 更新屏幕控件, 200ms周期
 *          Task_WiFi   (优先级1, 栈512) - WiFi通信: ESP8266数据收发
 *          Task_Fault  (优先级1, 栈256) - 故障监测: 500ms巡检, 声光报警
 */
#ifndef __APP_TASKS_H
#define __APP_TASKS_H

#include "main.h"

/* ======================== 任务函数 ======================== */

/**
 * @brief  Task_Touch: 触摸屏通信任务 (优先级3)
 * @note   阻塞等待USART1接收信号量
 *         解析触摸事件帧 -> 更新系统状态 -> 执行硬件操作
 *         检测通信超时 (>100ms) -> 置位故障标志
 */
void Task_Touch(void *pvParameters);

/**
 * @brief  Task_Sensor: 传感器数据采集任务 (优先级2)
 * @note   定时100ms触发
 *         ADC采集(光敏) + DHT11读取(温湿度)
 *         滑动滤波 + 偏差检测
 *         数据通过消息队列发送至Task_Display和Task_WiFi
 */
void Task_Sensor(void *pvParameters);

/**
 * @brief  Task_Display: 界面刷新任务 (优先级2)
 * @note   等待传感器数据消息
 *         更新触摸屏控件 (数值/曲线/状态)
 *         200ms刷新周期
 */
void Task_Display(void *pvParameters);

/**
 * @brief  Task_WiFi: WiFi通信任务 (优先级1)
 * @note   初始化时连接WiFi和TCP服务器
 *         阻塞等待传感器数据 -> 封装JSON -> 发送
 *         心跳保活 (5s超时)
 *         发送失败重试 (最多3次) -> 降级为本地模式
 */
void Task_WiFi(void *pvParameters);

/**
 * @brief  Task_Fault: 故障巡检任务 (优先级1)
 * @note   定时500ms巡检各任务状态标志
 *         检测到故障 -> 更新屏幕故障代码 + 声光报警
 *         故障恢复 -> 清除标志 + 关闭报警
 */
void Task_Fault(void *pvParameters);

#endif /* __APP_TASKS_H */
