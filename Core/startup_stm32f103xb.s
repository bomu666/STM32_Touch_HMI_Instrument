;******************************************************************************
; * @file     startup_stm32f103xb.s
; * @brief    STM32F103C8Tx Cortex-M3 启动文件
; * @note     使用ARM Compiler 6 (armclang) 汇编语法
; *           包含: 向量表, Reset_Handler, 默认中断处理
; *           堆栈大小可在此调整
;******************************************************************************

                PRESERVE8
                THUMB

; ======================== 堆和栈配置 ========================
Stack_Size      EQU     0x00000400      ; 1KB 系统栈
Heap_Size       EQU     0x00000800      ; 2KB 堆 (FreeRTOS使用heap_4管理内存, 此配置实际较少使用)

                AREA    STACK, NOINIT, READWRITE, ALIGN=3
Stack_Mem       SPACE   Stack_Size
__initial_sp

                AREA    HEAP, NOINIT, READWRITE, ALIGN=3
__heap_base
Heap_Mem        SPACE   Heap_Size
__heap_limit

                PRESERVE8
                THUMB

; ======================== 向量表 ========================
; 注意: 使用DCD而非DCI确保对齐

                AREA    RESET, DATA, READONLY
                EXPORT  __Vectors
                EXPORT  __Vectors_End
                EXPORT  __Vectors_Size

__Vectors       DCD     __initial_sp               ; 栈顶指针
                DCD     Reset_Handler              ; 复位向量
                DCD     NMI_Handler
                DCD     HardFault_Handler
                DCD     MemManage_Handler
                DCD     BusFault_Handler
                DCD     UsageFault_Handler
                DCD     0                          ; 保留
                DCD     0                          ; 保留
                DCD     0                          ; 保留
                DCD     0                          ; 保留
                DCD     SVC_Handler
                DCD     DebugMon_Handler
                DCD     0                          ; 保留
                DCD     PendSV_Handler
                DCD     SysTick_Handler

                ; 外设中断向量 (STM32F103xB: 56个)
                DCD     WWDG_IRQHandler            ; Window Watchdog
                DCD     PVD_IRQHandler             ; PVD through EXTI Line detect
                DCD     TAMPER_IRQHandler          ; Tamper
                DCD     RTC_IRQHandler             ; RTC
                DCD     FLASH_IRQHandler           ; Flash
                DCD     RCC_IRQHandler             ; RCC
                DCD     EXTI0_IRQHandler           ; EXTI Line 0
                DCD     EXTI1_IRQHandler           ; EXTI Line 1
                DCD     EXTI2_IRQHandler           ; EXTI Line 2
                DCD     EXTI3_IRQHandler           ; EXTI Line 3
                DCD     EXTI4_IRQHandler           ; EXTI Line 4
                DCD     DMA1_Channel1_IRQHandler   ; DMA1 Channel 1
                DCD     DMA1_Channel2_IRQHandler   ; DMA1 Channel 2
                DCD     DMA1_Channel3_IRQHandler   ; DMA1 Channel 3
                DCD     DMA1_Channel4_IRQHandler   ; DMA1 Channel 4
                DCD     DMA1_Channel5_IRQHandler   ; DMA1 Channel 5
                DCD     DMA1_Channel6_IRQHandler   ; DMA1 Channel 6
                DCD     DMA1_Channel7_IRQHandler   ; DMA1 Channel 7
                DCD     ADC1_2_IRQHandler          ; ADC1 and ADC2
                DCD     USB_HP_CAN1_TX_IRQHandler  ; USB High Priority or CAN1 TX
                DCD     USB_LP_CAN1_RX0_IRQHandler ; USB Low Priority or CAN1 RX0
                DCD     CAN1_RX1_IRQHandler        ; CAN1 RX1
                DCD     CAN1_SCE_IRQHandler        ; CAN1 SCE
                DCD     EXTI9_5_IRQHandler         ; EXTI Line[9:5]
                DCD     TIM1_BRK_IRQHandler        ; TIM1 Break
                DCD     TIM1_UP_IRQHandler         ; TIM1 Update
                DCD     TIM1_TRG_COM_IRQHandler    ; TIM1 Trigger and Commutation
                DCD     TIM1_CC_IRQHandler         ; TIM1 Capture Compare
                DCD     TIM2_IRQHandler            ; TIM2
                DCD     TIM3_IRQHandler            ; TIM3 (背光PWM)
                DCD     TIM4_IRQHandler            ; TIM4 (电机PWM)
                DCD     I2C1_EV_IRQHandler         ; I2C1 Event
                DCD     I2C1_ER_IRQHandler         ; I2C1 Error
                DCD     I2C2_EV_IRQHandler         ; I2C2 Event
                DCD     I2C2_ER_IRQHandler         ; I2C2 Error
                DCD     SPI1_IRQHandler            ; SPI1
                DCD     SPI2_IRQHandler            ; SPI2
                DCD     USART1_IRQHandler          ; USART1 (触摸屏)
                DCD     USART2_IRQHandler          ; USART2
                DCD     USART3_IRQHandler          ; USART3 (ESP8266)
                DCD     EXTI15_10_IRQHandler       ; EXTI Line[15:10]
                DCD     RTC_Alarm_IRQHandler       ; RTC Alarm
                DCD     USBWakeUp_IRQHandler       ; USB Wakeup

                ; 额外的中断向量 (STM32F103 high-density没有, 但保留兼容)
                DCD     TIM8_BRK_IRQHandler
                DCD     TIM8_UP_IRQHandler
                DCD     TIM8_TRG_COM_IRQHandler
                DCD     TIM8_CC_IRQHandler
                DCD     ADC3_IRQHandler
                DCD     FSMC_IRQHandler
                DCD     SDIO_IRQHandler
                DCD     TIM5_IRQHandler
                DCD     SPI3_IRQHandler
                DCD     UART4_IRQHandler
                DCD     UART5_IRQHandler
                DCD     TIM6_IRQHandler
                DCD     TIM7_IRQHandler
                DCD     DMA2_Channel1_IRQHandler
                DCD     DMA2_Channel2_IRQHandler
                DCD     DMA2_Channel3_IRQHandler
                DCD     DMA2_Channel4_5_IRQHandler

__Vectors_End

__Vectors_Size  EQU     __Vectors_End - __Vectors

; ======================== 默认中断处理宏 ========================
                AREA    |.text|, CODE, READONLY

; ======================== 复位处理 ========================
Reset_Handler   PROC
                EXPORT  Reset_Handler             [WEAK]
                IMPORT  __main
                IMPORT  SystemInit
                LDR     R0, =SystemInit
                BLX     R0
                LDR     R0, =__main
                BX      R0
                ENDP

; ======================== 弱定义默认中断处理 ========================
; 弱定义意味着用户可以在外部重写(如stm32f1xx_it.c), 链接时自动替换

                MACRO
                Default_Handler  $name
$name           PROC
                EXPORT  $name    [WEAK]
                B       .
                ENDP
                MEND

Default_Handler NMI_Handler
Default_Handler HardFault_Handler
Default_Handler MemManage_Handler
Default_Handler BusFault_Handler
Default_Handler UsageFault_Handler
Default_Handler SVC_Handler
Default_Handler DebugMon_Handler
Default_Handler PendSV_Handler
Default_Handler SysTick_Handler

Default_Handler WWDG_IRQHandler
Default_Handler PVD_IRQHandler
Default_Handler TAMPER_IRQHandler
Default_Handler RTC_IRQHandler
Default_Handler FLASH_IRQHandler
Default_Handler RCC_IRQHandler
Default_Handler EXTI0_IRQHandler
Default_Handler EXTI1_IRQHandler
Default_Handler EXTI2_IRQHandler
Default_Handler EXTI3_IRQHandler
Default_Handler EXTI4_IRQHandler
Default_Handler DMA1_Channel1_IRQHandler
Default_Handler DMA1_Channel2_IRQHandler
Default_Handler DMA1_Channel3_IRQHandler
Default_Handler DMA1_Channel4_IRQHandler
Default_Handler DMA1_Channel5_IRQHandler
Default_Handler DMA1_Channel6_IRQHandler
Default_Handler DMA1_Channel7_IRQHandler
Default_Handler ADC1_2_IRQHandler
Default_Handler USB_HP_CAN1_TX_IRQHandler
Default_Handler USB_LP_CAN1_RX0_IRQHandler
Default_Handler CAN1_RX1_IRQHandler
Default_Handler CAN1_SCE_IRQHandler
Default_Handler EXTI9_5_IRQHandler
Default_Handler TIM1_BRK_IRQHandler
Default_Handler TIM1_UP_IRQHandler
Default_Handler TIM1_TRG_COM_IRQHandler
Default_Handler TIM1_CC_IRQHandler
Default_Handler TIM2_IRQHandler
Default_Handler TIM3_IRQHandler
Default_Handler TIM4_IRQHandler
Default_Handler I2C1_EV_IRQHandler
Default_Handler I2C1_ER_IRQHandler
Default_Handler I2C2_EV_IRQHandler
Default_Handler I2C2_ER_IRQHandler
Default_Handler SPI1_IRQHandler
Default_Handler SPI2_IRQHandler
Default_Handler USART1_IRQHandler
Default_Handler USART2_IRQHandler
Default_Handler USART3_IRQHandler
Default_Handler EXTI15_10_IRQHandler
Default_Handler RTC_Alarm_IRQHandler
Default_Handler USBWakeUp_IRQHandler

Default_Handler TIM8_BRK_IRQHandler
Default_Handler TIM8_UP_IRQHandler
Default_Handler TIM8_TRG_COM_IRQHandler
Default_Handler TIM8_CC_IRQHandler
Default_Handler ADC3_IRQHandler
Default_Handler FSMC_IRQHandler
Default_Handler SDIO_IRQHandler
Default_Handler TIM5_IRQHandler
Default_Handler SPI3_IRQHandler
Default_Handler UART4_IRQHandler
Default_Handler UART5_IRQHandler
Default_Handler TIM6_IRQHandler
Default_Handler TIM7_IRQHandler
Default_Handler DMA2_Channel1_IRQHandler
Default_Handler DMA2_Channel2_IRQHandler
Default_Handler DMA2_Channel3_IRQHandler
Default_Handler DMA2_Channel4_5_IRQHandler

; ======================== 用户初始化代码 ========================
                ALIGN
                ENDIF
                END
