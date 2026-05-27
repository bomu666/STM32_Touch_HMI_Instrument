/**
 * @file    stm32f1xx_hal_conf.h
 * @brief   STM32F1xx HAL库配置头文件
 * @note    根据项目实际使用的外设模块进行使能/裁剪
 *          未使用的模块注释掉以减少编译体积
 */

#ifndef __STM32F1xx_HAL_CONF_H
#define __STM32F1xx_HAL_CONF_H

#ifdef __cplusplus
 extern "C" {
#endif

/* ======================== 模块使能 ======================== */

#define HAL_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED          /* ADC1 CH4 - 光敏电阻采集 */
#define HAL_CORTEX_MODULE_ENABLED       /* 内核功能 */
#define HAL_DMA_MODULE_ENABLED          /* USART1/3 DMA接收 */
#define HAL_FLASH_MODULE_ENABLED        /* Flash操作 */
#define HAL_GPIO_MODULE_ENABLED         /* GPIO控制 */
#define HAL_I2C_MODULE_ENABLED          /* I2C1 - 触摸面板 */
#define HAL_PWR_MODULE_ENABLED          /* 电源管理 */
#define HAL_RCC_MODULE_ENABLED          /* 时钟配置 */
#define HAL_TIM_MODULE_ENABLED          /* TIM3/TIM4 - PWM输出 */
#define HAL_UART_MODULE_ENABLED         /* USART1/3 - 串口通信 */

/* 本项目未使用, 已注释:
#define HAL_CAN_MODULE_ENABLED
#define HAL_CEC_MODULE_ENABLED
#define HAL_COMP_MODULE_ENABLED
#define HAL_CRC_MODULE_ENABLED
#define HAL_DAC_MODULE_ENABLED
#define HAL_ETH_MODULE_ENABLED
#define HAL_HCD_MODULE_ENABLED
#define HAL_I2S_MODULE_ENABLED
#define HAL_IRDA_MODULE_ENABLED
#define HAL_IWDG_MODULE_ENABLED
#define HAL_NAND_MODULE_ENABLED
#define HAL_NOR_MODULE_ENABLED
#define HAL_OPAMP_MODULE_ENABLED
#define HAL_PCD_MODULE_ENABLED
#define HAL_SMARTCARD_MODULE_ENABLED
#define HAL_SMBUS_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
#define HAL_SRAM_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED
#define HAL_TSC_MODULE_ENABLED
#define HAL_USB_MODULE_ENABLED
#define HAL_WWDG_MODULE_ENABLED
*/

/* ======================== 振荡器配置 ======================== */

#define HSE_VALUE            8000000UL  /* 外部高速晶振 8MHz */
#define HSI_VALUE            8000000UL  /* 内部RC振荡器 8MHz */
#define LSE_VALUE              32768UL  /* 外部低速晶振 32.768kHz (未使用) */
#define LSI_VALUE              40000UL  /* 内部低速RC 40kHz */

/* ======================== HAL驱动参数 ======================== */

/* 时钟节拍源: SysTick */
#define TICK_INT_PRIORITY           0x00U

/* 使能HAL_Delay的阻塞超时机制 */
#define USE_RTOS                    1
#define USE_HAL_UART_REGISTER_CALLBACKS      0U    /* 使用默认回调 */
#define USE_HAL_ADC_REGISTER_CALLBACKS       0U
#define USE_HAL_I2C_REGISTER_CALLBACKS       0U
#define USE_HAL_TIM_REGISTER_CALLBACKS       0U

/* ======================== 断言开关 ======================== */

#define assert_param(expr)  ((void)0U)
/* 调试时可启用: #define assert_param(expr)  ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__)) */

/* ======================== 包含HAL头文件 ======================== */

#ifdef HAL_MODULE_ENABLED
#include "stm32f1xx_hal.h"
#endif /* HAL_MODULE_ENABLED */

#ifdef HAL_ADC_MODULE_ENABLED
#include "stm32f1xx_hal_adc.h"
#endif /* HAL_ADC_MODULE_ENABLED */

#ifdef HAL_CORTEX_MODULE_ENABLED
#include "stm32f1xx_hal_cortex.h"
#endif /* HAL_CORTEX_MODULE_ENABLED */

#ifdef HAL_DMA_MODULE_ENABLED
#include "stm32f1xx_hal_dma.h"
#endif /* HAL_DMA_MODULE_ENABLED */

#ifdef HAL_FLASH_MODULE_ENABLED
#include "stm32f1xx_hal_flash.h"
#endif /* HAL_FLASH_MODULE_ENABLED */

#ifdef HAL_GPIO_MODULE_ENABLED
#include "stm32f1xx_hal_gpio.h"
#endif /* HAL_GPIO_MODULE_ENABLED */

#ifdef HAL_I2C_MODULE_ENABLED
#include "stm32f1xx_hal_i2c.h"
#endif /* HAL_I2C_MODULE_ENABLED */

#ifdef HAL_PWR_MODULE_ENABLED
#include "stm32f1xx_hal_pwr.h"
#endif /* HAL_PWR_MODULE_ENABLED */

#ifdef HAL_RCC_MODULE_ENABLED
#include "stm32f1xx_hal_rcc.h"
#endif /* HAL_RCC_MODULE_ENABLED */

#ifdef HAL_TIM_MODULE_ENABLED
#include "stm32f1xx_hal_tim.h"
#endif /* HAL_TIM_MODULE_ENABLED */

#ifdef HAL_UART_MODULE_ENABLED
#include "stm32f1xx_hal_uart.h"
#endif /* HAL_UART_MODULE_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* __STM32F1xx_HAL_CONF_H */
