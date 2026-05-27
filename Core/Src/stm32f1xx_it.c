/**
 * @file    stm32f1xx_it.c
 * @brief   中断服务程序 - STM32F103C8T6
 * @note    USART1/3空闲中断用于触摸屏和WiFi模块的DMA接收
 *          SysTick供HAL和FreeRTOS共用
 */

#include "main.h"

/* HAL外设句柄 (由Peripheral_Init中CubeMX生成代码初始化) */
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart3;

/******************************************************************************/
/*                        系统异常处理                                        */
/******************************************************************************/

void NMI_Handler(void)
{
    /* 不可屏蔽中断 - 通常不处理, 仅记录 */
    while (1);
}

void HardFault_Handler(void)
{
    /* 硬件错误: 关闭所有输出, 快速闪烁报警 */
    HAL_GPIO_WritePin(LED_FAULT_PORT, LED_FAULT_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_PORT,    BUZZER_PIN,    GPIO_PIN_SET);
    __disable_irq();
    while (1);
}

void MemManage_Handler(void)
{
    /* 内存管理错误 - MPU违例 */
    __disable_irq();
    while (1);
}

void BusFault_Handler(void)
{
    /* 总线错误 - 非法地址访问 */
    __disable_irq();
    while (1);
}

void UsageFault_Handler(void)
{
    /* 用法错误 - 未定义指令/状态违例 */
    __disable_irq();
    while (1);
}

void SVC_Handler(void)
{
    /* FreeRTOS SVC调用 - 由port.c接管 */
}

void DebugMon_Handler(void)
{
    /* 调试监视器 */
}

void PendSV_Handler(void)
{
    /* FreeRTOS PendSV - 由port.c接管 */
}

/******************************************************************************/
/*                        SysTick中断                                         */
/******************************************************************************/

void SysTick_Handler(void)
{
    HAL_IncTick();
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        xPortSysTickHandler();
    }
}

/******************************************************************************/
/*                        外设中断处理                                        */
/******************************************************************************/

/* USART1 - 触摸屏串口通信 */
void USART1_IRQHandler(void)
{
    if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(&huart1);
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xSemaphoreGiveFromISR(xSemUART1_RX, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
    HAL_UART_IRQHandler(&huart1);
}

/* USART3 - ESP8266 WiFi模块通信 */
void USART3_IRQHandler(void)
{
    if (__HAL_UART_GET_FLAG(&huart3, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(&huart3);
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xSemaphoreGiveFromISR(xSemUART3_RX, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
    HAL_UART_IRQHandler(&huart3);
}

/* DMA1 Channel5 - USART1 RX DMA */
void DMA1_Channel5_IRQHandler(void)
{
    HAL_DMA_IRQHandler(huart1.hdmarx);
}

/* DMA1 Channel2 - USART3 RX DMA (根据CubeMX配置调整通道号) */
void DMA1_Channel2_IRQHandler(void)
{
    HAL_DMA_IRQHandler(huart3.hdmarx);
}

/* I2C1 事件中断 - 触摸面板 */
void I2C1_EV_IRQHandler(void)
{
    HAL_I2C_EV_IRQHandler(&hi2c1);
}

/* I2C1 错误中断 */
void I2C1_ER_IRQHandler(void)
{
    HAL_I2C_ER_IRQHandler(&hi2c1);
}

/* TIM4 - 电机PWM (溢出/更新中断, 可选) */
void TIM4_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim4);
}

/* TIM3 - 背光PWM (溢出/更新中断, 可选) */
void TIM3_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim3);
}

/**
 * @brief  HAL中断处理过程结束时调用的回调
 *         HAL_UART_RxCpltCallback中释放二值信号量通知任务
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == TOUCH_USART) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xSemaphoreGiveFromISR(xSemUART1_RX, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/**
 * @brief  断言失败回调 (调试用)
 */
void assert_failed(uint8_t *file, uint32_t line)
{
    __disable_irq();
    while (1);
}
