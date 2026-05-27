/**
 * @file    app_tasks.c
 * @brief   FreeRTOS任务实现 - 系统5大任务
 * @note    任务间通信: 消息队列 + 信号量
 *          抢占式调度: Touch(3) > Sensor(2) = Display(2) > WiFi(1) = Fault(1)
 */

#include "app_tasks.h"
#include "fault_diagnosis.h"
#include "data_manager.h"
#include "dht11.h"
#include "photoresistor.h"
#include "motor.h"
#include "esp8266.h"
#include "touch_screen.h"
#include <stdio.h>
#include <string.h>

/* ======================== Task_Touch: 触摸屏通信 (优先级3) ======================== */

void Task_Touch(void *pvParameters)
{
    TS_Frame_t frame;
    uint16_t cmd_data;

    /* 初始化 */
    touch_screen_init();
    if (touch_screen_handshake() != 0) {
        /* 握手失败: 置位故障 */
        fault_set(FAULT_TOUCH_TIMEOUT);
    }

    /* 进入主界面 */
    touch_screen_switch_page(PAGE_MAIN);
    touch_screen_set_backlight(80);

    for (;;) {
        /* 阻塞等待触摸事件信号量 (由USART1_IDLE中断给出) */
        if (xSemaphoreTake(xSemUART1_RX, pdMS_TO_TICKS(TOUCH_TIMEOUT)) == pdTRUE) {
            /* 获取DMA接收长度 */
            uint16_t rx_len = UART_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(huart1.hdmarx);

            if (rx_len > 0 && rx_len < UART_RX_BUF_SIZE) {
                /* 解析触摸事件帧 */
                if (touch_screen_parse_frame(ts_rx_buf, rx_len, &frame) == 0) {
                    /* 根据指令类型执行操作 */
                    switch (frame.cmd) {
                    case TS_CMD_BUTTON_PRESS:
                        /* 按钮事件: data[0]=按钮ID */
                        switch (frame.data[0]) {
                        case BTN_LED:
                            g_SysState.led_status = !g_SysState.led_status;
                            touch_screen_update_status(BTN_LED, g_SysState.led_status);
                            break;
                        case BTN_HEATER:
                            g_SysState.heater_status = !g_SysState.heater_status;
                            cmd_data = g_SysState.heater_status ? 80 : 0;
                            xQueueSend(xQueueMotorCmd, &cmd_data, 0);
                            touch_screen_update_status(BTN_HEATER, g_SysState.heater_status);
                            break;
                        case BTN_FAN:
                            g_SysState.fan_status = !g_SysState.fan_status;
                            cmd_data = g_SysState.fan_status ? 100 : 0;
                            xQueueSend(xQueueMotorCmd, &cmd_data, 0);
                            touch_screen_update_status(BTN_FAN, g_SysState.fan_status);
                            break;
                        default:
                            break;
                        }
                        break;

                    case TS_CMD_SLIDER_CHANGE:
                        /* 滑动条: data[0]=控件ID, data[1]=值 */
                        cmd_data = frame.data[1];
                        xQueueSend(xQueueMotorCmd, &cmd_data, 0);
                        break;

                    case TS_CMD_PAGE_SWITCH:
                        /* 页面切换: data[0]=目标页ID */
                        touch_screen_switch_page(frame.data[0]);
                        break;

                    default:
                        /* 未知指令: 忽略 */
                        break;
                    }

                    /* 通知Display任务更新界面 */
                    xQueueSend(xQueueTouchCmd, &frame.cmd, 0);
                }
                /* 帧头错误: 丢弃, 等待下一帧 */
            }

            /* 重新启动DMA接收 */
            HAL_UARTEx_ReceiveToIdle_DMA(&huart1, ts_rx_buf, UART_RX_BUF_SIZE);
        } else {
            /* 超时: 置位触摸屏超时故障 */
            fault_set(FAULT_TOUCH_TIMEOUT);
        }
    }
}

/* ======================== Task_Sensor: 传感器采集 (优先级2) ======================== */

static uint16_t prev_light_value = 0;
static uint8_t  deviation_counter = 0;
static uint8_t  adc_error_counter = 0;

void Task_Sensor(void *pvParameters)
{
    TickType_t xLastWakeTime;
    DHT11_Data_t dht11_data;
    SensorData_t sensor;
    uint8_t dht_ret;

    /* 初始化 */
    light_init();
    dht11_init();
    xLastWakeTime = xTaskGetTickCount();

    for (;;) {
        /* 精确周期延时: 100ms */
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(SENSOR_PERIOD_MS));

        /* ----- 光敏电阻采集 ----- */
        uint16_t raw_adc = light_read_raw();
        if (raw_adc == 0) {
            /* ADC读取超时 */
            adc_error_counter++;
            if (adc_error_counter >= MAX_RETRY_COUNT) {
                fault_set(FAULT_ADC_ERROR);
            }
        } else {
            adc_error_counter = 0;

            /* 滑动滤波 */
            uint16_t filtered = light_filter(raw_adc);

            /* 偏差检测 */
            if (light_check_deviation(filtered, prev_light_value)) {
                deviation_counter++;
                if (deviation_counter >= MAX_RETRY_COUNT) {
                    fault_set(FAULT_SENSOR_DEVIATION);
                }
                /* 保持上次值 */
            } else {
                deviation_counter = 0;
                prev_light_value = filtered;
            }

            /* ADC -> Lux 转换 */
            sensor.light_lux = light_adc_to_lux(filtered);
        }

        /* ----- DHT11温湿度采集 ----- */
        dht_ret = dht11_read(&dht11_data);
        if (dht_ret == 0) {
            dht11_convert(&dht11_data, &sensor.temperature, &sensor.humidity);
            sensor.data_valid = 1;
        } else if (dht_ret == 1) {
            /* 校验错误: 丢弃, 使用上次有效值 */
            sensor.data_valid = 0;
            fault_set(FAULT_DHT11_ERROR);
        } else {
            /* 超时错误 */
            sensor.data_valid = 0;
            fault_set(FAULT_DHT11_ERROR);
        }

        /* 更新全局传感器数据 */
        g_SensorData = sensor;

        /* 通过消息队列发送到Display和WiFi任务 */
        xQueueSend(xQueueSensorData, &sensor, 0);
    }
}

/* ======================== Task_Display: 界面刷新 (优先级2) ======================== */

void Task_Display(void *pvParameters)
{
    SensorData_t sensor;
    char disp_buf[64];

    for (;;) {
        /* 等待传感器数据 (超时200ms) */
        if (xQueueReceive(xQueueSensorData, &sensor, pdMS_TO_TICKS(DISPLAY_PERIOD_MS)) == pdTRUE) {
            if (sensor.data_valid) {
                /* 更新温度显示 */
                touch_screen_update_value(0x30, sensor.temperature);

                /* 更新湿度显示 */
                touch_screen_update_value(0x31, sensor.humidity);

                /* 更新光照显示 */
                touch_screen_update_value(0x32, (float)sensor.light_lux);
            }
        }

        /* 更新系统状态控件 (即使无新传感器数据也刷新) */
        touch_screen_update_status(BTN_LED,    g_SysState.led_status);
        touch_screen_update_status(BTN_HEATER, g_SysState.heater_status);
        touch_screen_update_status(BTN_FAN,    g_SysState.fan_status);

        /* 更新WiFi状态 */
        if (g_SysState.wifi_connected) {
            touch_screen_update_text(0x40, "已连接");
        } else {
            touch_screen_update_text(0x40, "未连接");
        }

        /* 显示故障代码 (如有) */
        if (g_SysState.fault_code != FAULT_NONE) {
            snprintf(disp_buf, sizeof(disp_buf), "E%02X", g_SysState.fault_code);
            touch_screen_update_text(0x50, disp_buf);
        }

        vTaskDelay(pdMS_TO_TICKS(DISPLAY_PERIOD_MS));
    }
}

/* ======================== Task_WiFi: WiFi通信 (优先级1) ======================== */

void Task_WiFi(void *pvParameters)
{
    SensorData_t sensor;
    char json_buf[256];
    uint8_t retry_count = 0;
    uint8_t ret;

    /* 初始化ESP8266并连接WiFi */
    esp8266_init();

    ret = esp8266_connect_wifi();
    if (ret != 0) {
        /* WiFi连接失败: 降级为本地模式 */
        g_SysState.wifi_connected = 0;
        fault_set(FAULT_WIFI_ERROR);
        esp8266_local_mode();
        vTaskSuspend(NULL);  /* 挂起本任务 */
    }

    g_SysState.wifi_connected = 1;

    for (;;) {
        /* 阻塞等待传感器数据 (超时5s用作心跳) */
        if (xQueueReceive(xQueueSensorData, &sensor, pdMS_TO_TICKS(WIFI_HEARTBEAT_S * 1000)) == pdTRUE) {
            /* 有数据: 封装JSON并发送 */
            if (data_to_json(&sensor, json_buf, sizeof(json_buf)) > 0) {
                ret = esp8266_send_data(json_buf);
                if (ret == 0) {
                    retry_count = 0;  /* 发送成功: 清零重试计数 */
                } else {
                    /* 发送失败: 重试 */
                    retry_count++;
                    if (retry_count >= MAX_RETRY_COUNT) {
                        fault_set(FAULT_WIFI_SEND_ERROR);
                        goto WIFI_ERROR;
                    }
                }
            }
        } else {
            /* 超时: 发送心跳包检查连接 */
            if (esp8266_check_connection() != 0) {
                /* 连接断开: 重连 */
                if (esp8266_reconnect() != 0) {
                    fault_set(FAULT_WIFI_ERROR);
                    goto WIFI_ERROR;
                }
            }
        }
    }

WIFI_ERROR:
    /* WiFi不可恢复: 降级为本地模式 */
    g_SysState.wifi_connected = 0;
    esp8266_local_mode();
    vTaskSuspend(NULL);
}

/* ======================== Task_Fault: 故障巡检 (优先级1) ======================== */

static uint8_t recovery_counter = 0;

void Task_Fault(void *pvParameters)
{
    TickType_t xLastWakeTime;

    fault_init();
    xLastWakeTime = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(FAULT_CHECK_PERIOD_MS));

        /* 获取当前故障代码 */
        uint8_t current_fault = fault_get_current();

        if (current_fault != FAULT_NONE) {
            /* 有故障: 开启声光报警 */
            fault_alarm_on();

            /* 更新屏幕故障代码 */
            g_SysState.fault_code = current_fault;

            /* 检查是否恢复 */
            if (fault_check_recovery()) {
                recovery_counter++;
                if (recovery_counter >= 3) {
                    /* 连续3次巡检正常: 恢复 */
                    fault_clear(current_fault);
                    fault_alarm_off();
                    g_SysState.fault_code = FAULT_NONE;
                    recovery_counter = 0;

                    /* 更新屏幕: 清除故障码 */
                    touch_screen_update_text(0x50, "");
                }
            } else {
                recovery_counter = 0;
            }
        }
    }
}
