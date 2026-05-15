/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdio.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart1_rx;

/* USER CODE BEGIN PV */

uint8_t trigger_cmd = 0;  // 這裡是全域變數，整個程式（包含中斷）都認得它

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    extern uint8_t trigger_cmd;
    if (huart->Instance == USART1) {
        if (trigger_cmd == 'U') {
            printf("\r\n[App] Update Command Received! Rebooting...\r\n");
            HAL_Delay(500);
            HAL_NVIC_SystemReset();
        }
        // 重新啟動中斷接收，不然只會觸發一次
        HAL_UART_Receive_IT(&huart1, &trigger_cmd, 1);
    }
}


/*
在 App 收到 'U' 指令後，App 正在快閃燈、跑邏輯，它沒辦法直接變身成 Bootloader。
唯一的方法就是，讓 CPU 重新回到 0 號位置，這樣警衛（Bootloader）就會重新上班

HAL_UART_RxCpltCallback 是一個函式定義。
在 C 語言中，如果你想在 main 裡面（或是被系統呼叫時）使用某個東西，
最好在檔案的前面就先讓編譯器看到它。

在 C 語言中，如果你在 A 檔案定義了一個變數，但想在 B 檔案裡使用它，你就必須用 extern。
這是在告訴編譯器，我知道你現在沒看到 trigger_cmd 的定義，但我向你保證它就在某個地方。
定義 (Definition)：uint8_t trigger_cmd;
宣告 (Declaration)：extern uint8_t trigger_cmd;

在 HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) 中，那個 *huart
指向了真正發生中斷的那台 UART 的所有資料。

UART_HandleTypeDef 是一個很大的結構，裡面裝了很多東西。其中最重要的一個欄位叫做 Instance。
Instance：存放的是這台 UART 的「硬體暫存器基地址」（例如 0x40011000）。

_IT：代表 Interrupt（中斷）。
告訴硬體，如果收到 1 個 Byte 的資料，就立刻打斷我正在做的事（發送中斷），
然後去執行 Callback 函式。
為什麼 Callback 裡面要「自己呼叫自己」？因為 STM32 的 HAL 庫中斷是 「一次性」 的。

*/

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  SCB->VTOR = 0x08008000;
  printf("\r\n[App] Running Version 1.0 at 0x08008000\r\n");
  printf("[App] Fast blinking LED... Send 'U' via WiFi to update.\r\n");

  /*
  SCB->VTOR = 0x08008000; 
  如果沒有這一行，你的 App 雖然能跑，但只要遇到中斷（例如按鈕、定時器、UART 接收），
  系統就會立刻崩潰或跑回 Bootloader。

  VTOR 的全名是 Vector Table Offset Register（向量表偏移暫存器）。
  向量表 (Vector Table)：就是一張「中斷處理清單」。
  上面寫著：如果發生 A 中斷，請去地址 X；如果發生 B 中斷，請去地址 Y。

  SCB：這是系統控制區（System Control Block），屬於 ARM 核心的設定指標。

  STM32 預設的中斷清單位址是在 0x08000000
  當你的 CPU 跳轉到 App (0x08008000) 執行時，硬體的中斷指針預設還是指向 0x08000000。
  時候如果 UART 收到資料觸發中斷，CPU 會跑去「Bootloader 的清單」找處理方法。
  但 Bootloader 早就不在位子上了，結果就是程式跑錯棚，直接當機（HardFault）。


  */

  // 2. 啟動第一次中斷接收
  HAL_UART_Receive_IT(&huart1, &trigger_cmd, 1);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

	  HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
	  HAL_Delay(100);


    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream2_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pin : PD12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

int __io_putchar(int ch) {
    HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    // 把傳進來的一個字 (ch)，透過 UART2 傳送出去

    return ch;

    //回傳這個字，代表傳送完成

    //HAL_MAX_DELAY：一定要傳完，傳不完就死等（保證訊息不會漏掉）。

    //(uint8_t *)&ch：因為 ch 是 int，而函式需要 uint8_t 的地址，所以我們把它強制轉型。

    
}

/*
在電腦（PC）上，printf 預設是把字印到螢幕（Standard Output）。但在單晶片（STM32）上，沒有螢幕，
我們通常希望把訊息透過 UART（串口） 傳送到電腦的螢幕上。

__io_putchar 就像是一個「插槽」：
C 語言的標準庫（Standard Library）在執行 printf 時，最終都會去呼叫一個叫做 putchar 的底層函式。
你現在寫下這段程式，就是把這個底層函式「掉包」成 UART 傳輸。

這叫 「Retargeting（重新導向）」。

*/


/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
