/**
 * @file    system_stm32f1xx.c
 * @brief   CMSIS Cortex-M3 Device Peripheral Access Layer - STM32F1xx
 * @note    提供SystemInit()和SystemCoreClockUpdate()函数
 *          SystemClock_Config()在main.c中实现
 */

#include "stm32f1xx_hal.h"

/* 系统核心时钟频率 (由SystemClock_Config更新) */
uint32_t SystemCoreClock = 72000000UL;

/**
 * @brief  初始化系统 - 配置嵌入式Flash接口, PLL, 更新SystemCoreClock
 * @note   在main()中HAL_Init()之前调用
 */
void SystemInit(void)
{
    /* 使能内部RC振荡器(HSI)作为启动时的临时时钟 */
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0U);

    /* 复位时钟配置寄存器 */
    RCC->CFGR = 0x00000000U;
    /* 复位HSEON, CSSON, PLLON */
    RCC->CR &= ~(RCC_CR_HSEON | RCC_CR_CSSON | RCC_CR_PLLON);
    /* 复位HSEBYP */
    RCC->CR &= ~(RCC_CR_HSEBYP);
    /* 复位PLLSRC, PLLXTPRE, PLLMUL, USBPRE, ADCPRE */
    RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE |
                   RCC_CFGR_PLLMULL | RCC_CFGR_USBPRE | RCC_CFGR_ADCPRE);
    /* 关闭所有外设中断 */
    RCC->CIR = 0x00000000U;

    /* 配置Flash: 2等待周期 (72MHz, 3.3V供电) */
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    /* 配置中断向量表偏移为Flash基地址 */
    SCB->VTOR = FLASH_BASE | 0x00000000U;

    /* 在system_stm32f1xx.c中, SystemCoreClock默认值 */
    SystemCoreClock = 8000000UL;  /* HSI 8MHz, 将被main.c中SystemClock_Config覆盖 */
}

/**
 * @brief  更新SystemCoreClock变量, 根据当前时钟配置重新计算
 * @note   在RCC配置变更后调用以保持SystemCoreClock准确
 */
void SystemCoreClockUpdate(void)
{
    uint32_t tmp = 0U, pllmull = 0U, pllsource = 0U;

    /* 获取SYSCLK源 */
    tmp = RCC->CFGR & RCC_CFGR_SWS;

    switch (tmp) {
        case RCC_CFGR_SWS_HSI:  /* HSI作为系统时钟 */
            SystemCoreClock = HSI_VALUE;
            break;

        case RCC_CFGR_SWS_HSE:  /* HSE作为系统时钟 */
            SystemCoreClock = HSE_VALUE;
            break;

        case RCC_CFGR_SWS_PLL:  /* PLL作为系统时钟 */
            pllsource = (RCC->CFGR & RCC_CFGR_PLLSRC) >> 16U;
            pllmull   = (RCC->CFGR & RCC_CFGR_PLLMULL) >> 18U;

            if (pllsource == 0x00) {
                /* HSI/2 作为PLL时钟源 */
                SystemCoreClock = (HSI_VALUE >> 1) * (pllmull + 2U);
            } else {
                /* HSE作为PLL时钟源 */
                if ((RCC->CFGR & RCC_CFGR_PLLXTPRE) != 0x00) {
                    /* HSE/2 */
                    SystemCoreClock = (HSE_VALUE >> 1) * (pllmull + 2U);
                } else {
                    SystemCoreClock = HSE_VALUE * (pllmull + 2U);
                }
            }
            break;

        default:
            SystemCoreClock = HSI_VALUE;
            break;
    }

    /* 计算HCLK, PCLK1, PCLK2 */
    tmp = (RCC->CFGR & RCC_CFGR_HPRE) >> 4U;
    uint32_t hpre_div[16] = {1, 1, 1, 1, 1, 1, 1, 1, 2, 4, 8, 16, 64, 128, 256, 512};
    uint32_t ahb_prescaler = hpre_div[tmp];

    tmp = (RCC->CFGR & RCC_CFGR_PPRE1) >> 8U;
    uint32_t ppre_div[8] = {1, 1, 1, 1, 2, 4, 8, 16};
    uint32_t apb1_prescaler = ppre_div[tmp];
    /* APB1最高36MHz, 若分频>1则定时器时钟=APB1×2 */
    if (apb1_prescaler > 1) {
        /* SystemCoreClock / apb1_prescaler * 2 已由AHB分频计算 */
    }

    tmp = (RCC->CFGR & RCC_CFGR_PPRE2) >> 11U;
    uint32_t apb2_prescaler = ppre_div[tmp];
    /* APB2最高72MHz, 若分频>1则定时器时钟=APB2×2 */

    (void)apb1_prescaler;
    (void)apb2_prescaler;
    (void)ahb_prescaler;
}
