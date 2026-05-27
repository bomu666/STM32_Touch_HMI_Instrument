/**
 * @file    touch_screen.h
 * @brief   淘晶驰TC43-01串口触摸屏驱动
 * @note    通信: USART1, 115200bps, 8N1
 *          触摸: I2C1 (PB6=SCL, PB7=SDA)
 *          背光: TIM3 CH3 PWM (PB0)
 *          复位: PB1
 * @note    指令帧格式: 0x5A 0xA5 [长度] [指令码] [数据] [校验]
 */
#ifndef __TOUCH_SCREEN_H
#define __TOUCH_SCREEN_H

#include "main.h"

/* 触摸屏指令码 */
#define TS_CMD_BUTTON_PRESS     0x01  /* 按钮按下 */
#define TS_CMD_SLIDER_CHANGE    0x02  /* 滑动条变更 */
#define TS_CMD_PAGE_SWITCH      0x03  /* 页面切换 */

/* 系统页面ID */
#define PAGE_MAIN               0x00  /* 主界面 */
#define PAGE_SETTINGS           0x01  /* 设置界面 */
#define PAGE_DATA_MONITOR       0x02  /* 数据监控 */
#define PAGE_FAULT_INFO         0x03  /* 故障信息 */

/* 控件ID */
#define BTN_LED                 0x10
#define BTN_HEATER              0x11
#define BTN_FAN                 0x12
#define SLIDER_SPEED            0x20

/* 触摸屏指令帧结构 */
typedef struct {
    uint8_t  header[2];   /* 帧头: 0x5A, 0xA5 */
    uint8_t  length;      /* 数据长度 */
    uint8_t  cmd;         /* 指令码 */
    uint8_t  data[32];    /* 数据负载 */
    uint8_t  checksum;    /* 校验和 */
} TS_Frame_t;

/**
 * @brief  初始化触摸屏
 * @note   USART1配置, I2C1配置, 背光PWM配置
 */
void touch_screen_init(void);

/**
 * @brief  硬件复位触摸屏
 * @note   PB1拉低100ms后拉高
 */
void touch_screen_reset(void);

/**
 * @brief  发送握手信号并等待应答
 * @return 0=成功, 1=超时
 */
uint8_t touch_screen_handshake(void);

/**
 * @brief  向屏幕发送指令帧
 * @param  frame: 指令帧指针
 */
void touch_screen_send_frame(const TS_Frame_t *frame);

/**
 * @brief  解析接收到的触摸事件帧
 * @param  buf: 接收缓冲区
 * @param  len: 数据长度
 * @param  frame: 输出参数, 解析后的帧
 * @return 0=成功, 1=帧头错误
 */
uint8_t touch_screen_parse_frame(const uint8_t *buf, uint16_t len, TS_Frame_t *frame);

/**
 * @brief  更新屏幕上的数值显示
 * @param  widget_id: 控件ID
 * @param  value: 显示值
 */
void touch_screen_update_value(uint8_t widget_id, float value);

/**
 * @brief  更新屏幕上的文本
 * @param  widget_id: 控件ID
 * @param  text: 文本字符串
 */
void touch_screen_update_text(uint8_t widget_id, const char *text);

/**
 * @brief  更新屏幕上的状态指示
 * @param  widget_id: 控件ID
 * @param  state: 0=关闭, 1=开启
 */
void touch_screen_update_status(uint8_t widget_id, uint8_t state);

/**
 * @brief  设置背光亮度
 * @param  brightness: 0~100 (%)
 */
void touch_screen_set_backlight(uint8_t brightness);

/**
 * @brief  跳转到指定页面
 * @param  page_id: 页面ID
 */
void touch_screen_switch_page(uint8_t page_id);

#endif /* __TOUCH_SCREEN_H */
