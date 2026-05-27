/**
 * @file    motor.h
 * @brief   直流电机驱动 - CC1508A H桥驱动芯片
 * @note    PB9: PWM启停/调速 (TIM4 CH4, 1kHz)
 *          PB8: 方向控制 (高=正转, 低=反转)
 *          INB/IND固定接GND, 简化为单向开关模式
 */
#ifndef __MOTOR_H
#define __MOTOR_H

#include "main.h"

/* 电机状态枚举 */
typedef enum {
    MOTOR_STOP    = 0,
    MOTOR_FORWARD = 1,
    MOTOR_REVERSE = 2
} MotorState_t;

/* 电机控制参数 */
typedef struct {
    MotorState_t state;       /* 当前状态 */
    MotorState_t target_state;/* 目标状态 */
    uint8_t      speed;       /* 当前速度 0~100 (%) */
    uint8_t      target_speed;/* 目标速度 0~100 (%) */
} MotorControl_t;

/**
 * @brief  初始化电机驱动
 * @note   配置TIM4 CH4 PWM, PB8 GPIO
 */
void motor_init(void);

/**
 * @brief  设置电机速度
 * @param  speed: 速度百分比 0~100
 * @note   实现软启动: 每50ms步进5%直至目标值
 */
void motor_set_speed(uint8_t speed);

/**
 * @brief  设置电机方向
 * @param  dir: MOTOR_FORWARD / MOTOR_REVERSE / MOTOR_STOP
 * @note   换向时先刹车(PWM=0, 延时50ms), 再切换PB8, 延时20ms死区
 */
void motor_set_direction(MotorState_t dir);

/**
 * @brief  紧急停止
 * @note   立即关闭PWM输出, 忽略渐变过程
 */
void motor_emergency_stop(void);

/**
 * @brief  获取当前电机状态
 */
MotorState_t motor_get_state(void);

/**
 * @brief  获取当前速度百分比
 */
uint8_t motor_get_speed(void);

#endif /* __MOTOR_H */
