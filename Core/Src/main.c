/**
 * @file    main.c
 * @brief   基于STM32的触摸屏人机交互实验仪器 - 主程序
 * @note    系统时钟: HSE 8MHz -> PLL×9 -> SYSCLK 72MHz
 *          RTOS: FreeRTOS, 抢占式调度
 *          IDE:  Keil MDK
 */
#include "main.h"
#include "dht11.h"
#include "photoresistor.h"
#include "motor.h"
#include "esp8266.h"
#include "touch_screen.h"
#include "app_tasks.h"
#include "fault_diagnosis.h"

/* ======================== 全局变量 ======================== */
SystemState_t g_SysState = {0};
SensorData_t  g_SensorData = {0};

/* 消息队列句柄 */
QueueHandle_t xQueueSensorData = NULL;
QueueHandle_t xQueueTouchCmd   = NULL;
QueueHandle_t xQueueMotorCmd   = NULL;
QueueHandle_t xQueueFaultEvent = NULL;

/* 信号量句柄 */
SemaphoreHandle_t xSemUART1_RX  = NULL;
SemaphoreHandle_t xSemUART3_RX  = NULL;
SemaphoreHandle_t xSemI2C_Ready = NULL;

/* 任务句柄 */
TaskHandle_t hTaskTouch   = NULL;
TaskHandle_t hTaskSensor  = NULL;
TaskHandle_t hTaskDisplay = NULL;
TaskHandle_t hTaskWiFi    = NULL;
TaskHandle_t hTaskFault   = NULL;

/* DMA接收缓冲区 */
static uint8_t uart1_rx_buf[UART_RX_BUF_SIZE];
static uint8_t uart3_rx_buf[UART_RX_BUF_SIZE];

/* ======================== 系统时钟配置 ======================== */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* HSE 8MHz -> PLL×9 -> SYSCLK 72MHz */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL     = RCC_PLL_MUL9;  /* 8 × 9 = 72MHz */
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    /* AHB=72MHz, APB1=36MHz, APB2=72MHz */
    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK |
                                       RCC_CLOCKTYPE_SYSCLK |
                                       RCC_CLOCKTYPE_PCLK1 |
                                       RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}

/* ======================== GPIO 初始化 ======================== */
static void GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* LED和蜂鸣器 - 推挽输出 */
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;

    gpio.Pin = LED_FAULT_PIN;
    HAL_GPIO_Init(LED_FAULT_PORT, &gpio);
    gpio.Pin = LED_WIFI_PIN;
    HAL_GPIO_Init(LED_WIFI_PORT, &gpio);
    gpio.Pin = BUZZER_PIN;
    HAL_GPIO_Init(BUZZER_PORT, &gpio);

    /* 触摸屏控制和复位引脚 */
    gpio.Pin = TOUCH_RST_PIN | TOUCH_BLK_PIN;
    HAL_GPIO_Init(TOUCH_RST_PORT, &gpio);

    /* ESP8266控制引脚 */
    gpio.Pin = ESP_RST_PIN | ESP_CHPD_PIN;
    HAL_GPIO_Init(ESP_RST_PORT, &gpio);

    /* 初始状态: LED关闭, 蜂鸣器关闭 */
    HAL_GPIO_WritePin(LED_FAULT_PORT, LED_FAULT_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LED_WIFI_PORT,  LED_WIFI_PIN,  GPIO_PIN_SET);
    HAL_GPIO_WritePin(BUZZER_PORT,    BUZZER_PIN,    GPIO_PIN_RESET);
}

/* ======================== 外设初始化 ======================== */
static void Peripheral_Init(void)
{
    /* USART1 - 触摸屏通信 (115200, 8N1) */
    /* USART3 - ESP8266通信  (115200, 8N1) */
    /* I2C1   - 触摸面板      (100kHz) */
    /* ADC1   - 光敏电阻采集   (12bit, CH4) */
    /* TIM4   - 电机PWM       (1kHz) */
    /* TIM3   - 背光PWM       (1kHz) */

    /* 注: 详细初始化代码由STM32CubeMX自动生成,
     *     此处省略HAL外设配置代码以保持可读性.
     *     实际编译时需补充或使用CubeMX生成.
     */
}

/* ======================== 自检函数 ======================== */
static uint8_t SystemSelfTest(void)
{
    uint8_t err = FAULT_NONE;

    /* 检测USART1外设 */
    if (HAL_USART_GetState(TOUCH_USART) != HAL_USART_STATE_READY) {
        err = FAULT_TOUCH_TIMEOUT;
        return err;
    }

    /* 检测ADC1外设 */
    if (HAL_ADC_GetState(LIGHT_ADC) != HAL_ADC_STATE_READY) {
        err = FAULT_ADC_ERROR;
        return err;
    }

    /* 触摸屏复位握手 */
    touch_screen_reset();
    if (touch_screen_handshake() != 0) {
        err = FAULT_TOUCH_TIMEOUT;
        return err;
    }

    return err; /* FAULT_NONE = 0, 自检通过 */
}

/* ======================== FreeRTOS 对象创建 ======================== */
static void RTOS_Objects_Create(void)
{
    /* 消息队列: 队列长度 × 元素大小 */
    xQueueSensorData = xQueueCreate(5,  sizeof(SensorData_t));
    xQueueTouchCmd   = xQueueCreate(10, sizeof(uint16_t));
    xQueueMotorCmd   = xQueueCreate(3,  sizeof(uint16_t));
    xQueueFaultEvent = xQueueCreate(5,  sizeof(uint8_t));

    /* 信号量 */
    xSemUART1_RX  = xSemaphoreCreateBinary();
    xSemUART3_RX  = xSemaphoreCreateBinary();
    xSemI2C_Ready = xSemaphoreCreateBinary();
}

/* ======================== 主函数 ======================== */
int main(void)
{
    /* HAL库初始化 */
    HAL_Init();

    /* 系统时钟配置: HSE 8MHz -> PLLx9 -> 72MHz */
    SystemClock_Config();

    /* GPIO初始化 */
    GPIO_Init();

    /* 外设初始化 (USART, I2C, ADC, TIM) */
    Peripheral_Init();

    /* ===== 系统自检 ===== */
    uint8_t self_test_result = SystemSelfTest();
    if (self_test_result != FAULT_NONE) {
        /* 自检失败: 记录故障代码, 红灯闪烁, 系统挂起 */
        g_SysState.fault_code = self_test_result;
        while (1) {
            HAL_GPIO_TogglePin(LED_FAULT_PORT, LED_FAULT_PIN);
            HAL_Delay(500); /* 500ms周期闪烁 */
        }
    }

    /* 创建FreeRTOS内核对象 */
    RTOS_Objects_Create();

    /* 创建任务 */
    xTaskCreate(Task_Touch,   "Touch",   STACK_TOUCH,  NULL, PRIO_TOUCH,  &hTaskTouch);
    xTaskCreate(Task_Sensor,  "Sensor",  STACK_SENSOR, NULL, PRIO_SENSOR, &hTaskSensor);
    xTaskCreate(Task_Display, "Display", STACK_DISPLAY,NULL, PRIO_DISPLAY,&hTaskDisplay);
    xTaskCreate(Task_WiFi,    "WiFi",    STACK_WIFI,   NULL, PRIO_WIFI,   &hTaskWiFi);
    xTaskCreate(Task_Fault,   "Fault",   STACK_FAULT,  NULL, PRIO_FAULT,  &hTaskFault);

    /* 启动调度器 - 此后由FreeRTOS接管, main()不再返回 */
    vTaskStartScheduler();

    /* 正常情况下不会执行到这里 */
    while (1) {
        /* 调度器启动失败则闪烁报警 */
        HAL_GPIO_TogglePin(LED_FAULT_PORT, LED_FAULT_PIN);
        HAL_Delay(200);
    }
}

/* ======================== ISR和回调函数 ======================== */
/* 所有中断服务程序和HAL回调函数统一在 stm32f1xx_it.c 中定义,
 * 遵循STM32CubeMX标准项目结构, main.c仅保留应用初始化逻辑.
 */
