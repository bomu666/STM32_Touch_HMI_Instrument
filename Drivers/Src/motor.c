/**
 * @file    motor.c
 * @brief   直流电机驱动实现 - CC1508A H桥
 * @note    TIM4 CH4 (PB9) PWM输出, 频率1kHz, ARR=7199
 *          PB8 方向控制: 高=正转, 低=反转
 *          安全机制: 换向时先刹车(50ms) + 死区(20ms)
 *          软启动: 每50ms步进5%至目标速度
 */

#include "motor.h"
#include "cmsis_os.h"  /* FreeRTOS vTaskDelay */

static MotorControl_t g_Motor = {
    .state        = MOTOR_STOP,
    .target_state = MOTOR_STOP,
    .speed        = 0,
    .target_speed = 0
};

void motor_init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();

    /* PB8: 方向控制 (推挽输出) */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin   = MOTOR_INC_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_MEDIUM;
    HAL_GPIO_Init(MOTOR_INC_PORT, &gpio);

    /* PB9: PWM输出 (复用推挽) */
    gpio.Pin   = MOTOR_INA_PIN;
    gpio.Mode  = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(MOTOR_INA_PORT, &gpio);

    /* TIM4 PWM配置: 1kHz, ARR=7199 */
    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = 0;             /* 初始占空比 0% */
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim4, &oc, MOTOR_PWM_TIM_CH);

    /* 初始化状态下关闭输出 */
    HAL_GPIO_WritePin(MOTOR_INC_PORT, MOTOR_INC_PIN, GPIO_PIN_RESET);
}

void motor_set_speed(uint8_t speed)
{
    if (speed > 100) speed = 100;
    g_Motor.target_speed = speed;

    int16_t current_ccr = __HAL_TIM_GET_COMPARE(&htim4, MOTOR_PWM_TIM_CH);
    int16_t target_ccr  = (int16_t)((uint32_t)speed * MOTOR_PWM_ARR / 100);

    if (target_ccr == current_ccr) return;

    if (target_ccr > current_ccr) {
        /* 加速: 每50ms步进5% (360/100 ≈ 36 counts per 5%) */
        int16_t step = (int16_t)(MOTOR_PWM_ARR * 5 / 100);
        while (current_ccr < target_ccr) {
            current_ccr += step;
            if (current_ccr > target_ccr) current_ccr = target_ccr;
            __HAL_TIM_SET_COMPARE(&htim4, MOTOR_PWM_TIM_CH, (uint32_t)current_ccr);
            vTaskDelay(pdMS_TO_TICKS(50));
        }
    } else {
        /* 减速: 每50ms步进5% */
        int16_t step = (int16_t)(MOTOR_PWM_ARR * 5 / 100);
        while (current_ccr > target_ccr) {
            current_ccr -= step;
            if (current_ccr < target_ccr) current_ccr = target_ccr;
            if (current_ccr < 0) current_ccr = 0;
            __HAL_TIM_SET_COMPARE(&htim4, MOTOR_PWM_TIM_CH, (uint32_t)current_ccr);
            vTaskDelay(pdMS_TO_TICKS(50));
        }
    }

    g_Motor.speed = speed;
}

void motor_set_direction(MotorState_t dir)
{
    if (dir == g_Motor.state) return; /* 状态未改变 */

    if (dir == MOTOR_STOP) {
        motor_emergency_stop();
        g_Motor.state = MOTOR_STOP;
        return;
    }

    /* 运行时换向: 先刹车 */
    if (g_Motor.state != MOTOR_STOP) {
        __HAL_TIM_SET_COMPARE(&htim4, MOTOR_PWM_TIM_CH, 0);
        vTaskDelay(pdMS_TO_TICKS(50));  /* 刹车延时 */
    }

    /* 设置新方向 */
    if (dir == MOTOR_FORWARD) {
        HAL_GPIO_WritePin(MOTOR_INC_PORT, MOTOR_INC_PIN, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(MOTOR_INC_PORT, MOTOR_INC_PIN, GPIO_PIN_RESET);
    }
    vTaskDelay(pdMS_TO_TICKS(20));      /* 死区延时 (防H桥直通) */

    g_Motor.state       = dir;
    g_Motor.target_state = dir;
}

void motor_emergency_stop(void)
{
    /* 立即关闭PWM */
    __HAL_TIM_SET_COMPARE(&htim4, MOTOR_PWM_TIM_CH, 0);
    g_Motor.speed        = 0;
    g_Motor.target_speed = 0;
    g_Motor.state        = MOTOR_STOP;
    g_Motor.target_state = MOTOR_STOP;
}

MotorState_t motor_get_state(void)
{
    return g_Motor.state;
}

uint8_t motor_get_speed(void)
{
    return g_Motor.speed;
}
