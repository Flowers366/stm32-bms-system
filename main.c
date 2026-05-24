/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file main.c
  * @brief BMS 主控程序（BQ76920 完整适配版 - NTC 温度采集）
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "bms_task.h"
#include "bq76920.h"
#include <stdio.h>

/* Private variables ---------------------------------------------------------*/
CAN_HandleTypeDef hcan;
I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart1;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_CAN_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);

/* ========================= printf 重定向 ========================= */
int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 100);
    return ch;
}

/* ========================= 主函数 ========================= */
int main(void)
{
    HAL_Init();
    SystemClock_Config();

    /* 外设初始化 */
    MX_GPIO_Init();
    MX_CAN_Init();
    MX_I2C1_Init();
    MX_USART1_UART_Init();

    /* ================= USER CODE BEGIN 2 ================= */
    printf("=========================================\r\n");
    printf("   BMS System Start (BQ76920 + NTC)   \r\n");
    printf("=========================================\r\n");

    /* 启动 CAN */
    if (HAL_CAN_Start(&hcan) != HAL_OK)
    {
        printf("CAN Start Failed!\r\n");
        Error_Handler();
    }

    /* 配置 CAN 过滤器 */
    CAN_FilterTypeDef filter;
    filter.FilterActivation     = ENABLE;
    filter.FilterBank           = 0;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterIdHigh         = 0x0000;
    filter.FilterIdLow          = 0x0000;
    filter.FilterMaskIdHigh     = 0x0000;
    filter.FilterMaskIdLow      = 0x0000;
    filter.FilterMode           = CAN_FILTERMODE_IDMASK;
    filter.FilterScale          = CAN_FILTERSCALE_32BIT;

    if (HAL_CAN_ConfigFilter(&hcan, &filter) != HAL_OK)
    {
        printf("CAN Filter Config Failed!\r\n");
        Error_Handler();
    }

    /* BMS 初始化 */
    BMS_Task_Init();
    printf("BMS Init Success!\r\n\r\n");
    /* ================= USER CODE END 2 ================= */

    /* 主循环 */
    while (1)
    {
        BMS_Task();

        /* 定时上报 BQ76920 数据（每 1 秒上报一次） */
        static uint32_t report_tick = 0;
        if (HAL_GetTick() - report_tick >= 1000)
        {
            report_tick = HAL_GetTick();

            /* 读取电池数据 */
            uint16_t cell1 = BQ76920_ReadCellVoltage(0);
            uint16_t cell2 = BQ76920_ReadCellVoltage(1);
            uint16_t cell3 = BQ76920_ReadCellVoltage(2);
            float current_a = BQ76920_ReadCurrent_A();
            float temp_c    = BQ76920_ReadTemperature();     // 使用 BQ76920 内部或外部 NTC 温度

            /* 串口打印 */
            printf("Cell1: %4d mV | Cell2: %4d mV | Cell3: %4d mV\r\n", cell1, cell2, cell3);
            printf("Current: %6.2f A | Temp: %5.1f ℃\r\n", current_a, temp_c);
            printf("-----------------------------------------\r\n");
        }

        /* LED 心跳 500ms */
        static uint32_t led_tick = 0;
        if (HAL_GetTick() - led_tick > 500)
        {
            HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
            led_tick = HAL_GetTick();
        }

        HAL_Delay(100);
    }
}

/* ========================= 系统时钟配置 ========================= */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL     = RCC_PLL_MUL9;

    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                                       RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}

/* ========================= CAN 初始化 ========================= */
static void MX_CAN_Init(void)
{
    hcan.Instance = CAN1;
    hcan.Init.Prescaler         = 16;
    hcan.Init.Mode              = CAN_MODE_NORMAL;
    hcan.Init.SyncJumpWidth     = CAN_SJW_1TQ;
    hcan.Init.TimeSeg1          = CAN_BS1_13TQ;
    hcan.Init.TimeSeg2          = CAN_BS2_2TQ;
    HAL_CAN_Init(&hcan);
}

/* ========================= I2C 初始化 ========================= */
static void MX_I2C1_Init(void)
{
    hi2c1.Instance          = I2C1;
    hi2c1.Init.ClockSpeed   = 100000;
    hi2c1.Init.DutyCycle    = I2C_DUTYCYCLE_2;
    HAL_I2C_Init(&hi2c1);
}

/* ========================= UART 初始化 ========================= */
static void MX_USART1_UART_Init(void)
{
    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = 115200;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    HAL_UART_Init(&huart1);
}

/* ========================= GPIO 初始化 ========================= */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* LED (PC13) */
    GPIO_InitStruct.Pin   = GPIO_PIN_13;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* ALERT 中断输入 (PA0) */
    GPIO_InitStruct.Pin   = GPIO_PIN_0;
    GPIO_InitStruct.Mode  = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(EXTI0_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

/* ========================= 外部中断回调 ========================= */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0)
    {
        printf("ALERT Triggered!\r\n");
        // 可在此处添加 BQ76920 状态读取和处理
    }
}

/* ========================= 错误处理 ========================= */
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        HAL_Delay(100);
    }
}
