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
#include <string.h>  //  memcpy

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define APP_ADDRESS      0x08008000  // App 1 存放地址 (門牌)
#define APP_SIZE_MAX     (992 * 1024) // 最大 992KB
#define CHUNK_SIZE       128          // 每次接收 128 Bytes (一小包)

typedef void(*pFunction)(void);      // 跳轉用的函式指標定義

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

void Jump_To_App(void);
HAL_StatusTypeDef Write_Flash_Data(uint32_t StartAddress, uint8_t *Data, uint16_t Length);


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  printf("\r\n--- [OTA Bootloader v2.0] ---\r\n");
  printf("1. Initializing System...\r\n");

  // 慢閃燈：提示使用者現在是 Bootloader
  for(int i=0; i<3; i++) {
      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
      HAL_Delay(500);
      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
      HAL_Delay(500);
  }

  printf("2. Waiting 5s for OTA Command 'U' from ESP32...\r\n");

  uint8_t ota_flag = 0;
  // 監聽 USART1 (ESP32)，等待 5 秒看有沒有 'U'
  if (HAL_UART_Receive(&huart1, &ota_flag, 1, 5000) == HAL_OK && ota_flag == 'U') {

      printf(">> [OTA Mode] Command Received! Starting Update...\r\n");

      uint8_t  rx_buffer[CHUNK_SIZE];
      uint32_t flash_ptr = 0x08040000; // 備份區地址 (或是你自定的下載區)
      int      total_pkg = 8;          // 假設要收 8 包 (共 1024B)

      for (int p = 0; p < total_pkg; p++) {
          printf("   - Waiting Package %d/%d...\r\n", p+1, total_pkg);

          // 接收一包 (128B)
          if (HAL_UART_Receive(&huart1, rx_buffer, CHUNK_SIZE, 3000) == HAL_OK) {
              // 寫入 Flash (Write_Flash_Data 內部會處理擦除)
              if (Write_Flash_Data(flash_ptr, rx_buffer, CHUNK_SIZE) == HAL_OK) {
                  flash_ptr += CHUNK_SIZE;
                  printf("   - Package %d saved to 0x%08X\r\n", p+1, (unsigned int)flash_ptr);
              } else {
                  printf("!! [Error] Flash Write Error at Pkg %d\r\n", p+1);
                  break;
              }
          } else {
              printf("!! [Error] Receive Timeout! Aborting...\r\n");
              break;
          }
      }
      printf("3. Update Finished. Rebooting System...\r\n");
      HAL_Delay(1000);
      HAL_NVIC_SystemReset(); // 重啟，看是要進新 App 還是舊 App
  } else {
      printf("3. No Command. Checking and Jumping to Application...\r\n");
      Jump_To_App();
  }


  /*
  
  int total_pkg = 8; // 假設要收 8 包
  for (int p = 0; p < total_pkg; p++) { ... }
  可以收下更巨大的 App 檔案。它會把檔案拆成 8 個「小包裹（Chunks）」，一個一個收、一個一個存。
  這就是為什麼它多了 CHUNK_SIZE (128) 這個定義。

  flash_ptr += CHUNK_SIZE;
  每寫完一包 128 Bytes，地址指標就會自動往後移動 128。
  這樣下一包資料進來時，就會整齊地排在上一包後面，不會覆蓋掉舊資料。
  
  */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {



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
    return ch;
}




void Jump_To_App(void) {
    uint32_t jump_addr = *(volatile uint32_t*)(APP_ADDRESS + 4);
    pFunction Jump = (pFunction)jump_addr;

    // 檢查 MSP 指標是否在合理範圍 (RAM 區間)
    if ((*(volatile uint32_t*)APP_ADDRESS & 0x2FF00000) == 0x20000000) {
        printf("   - Valid App found. Jumping now...\r\n\n");
        __disable_irq(); // 關閉中斷防止跳轉失敗
        SysTick->CTRL = 0; // 關閉滴答定時器
        __set_MSP(*(volatile uint32_t*)APP_ADDRESS);
        Jump();
    } else {
        printf("!! [Error] No valid Application at 0x%08X\r\n", (unsigned int)APP_ADDRESS);
        while(1); // 停在此處
    }
}

/* --- Flash 擦除與寫入 (合併版) --- */
HAL_StatusTypeDef Write_Flash_Data(uint32_t StartAddress, uint8_t *Data, uint16_t Length) {
    HAL_StatusTypeDef status;
    HAL_FLASH_Unlock();

    // 每一包寫入前，如果它是該分區的起點，就進行擦除
    // 在論文中這叫「按需擦除策略」
    if (StartAddress == 0x08040000) {
        FLASH_EraseInitTypeDef EraseInitStruct;
        uint32_t SectorError;
        EraseInitStruct.TypeErase    = FLASH_TYPEERASE_SECTORS;
        EraseInitStruct.Sector       = FLASH_SECTOR_6; //對應 0x08040000
        EraseInitStruct.NbSectors    = 1;
        EraseInitStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3;
        HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError);
    }


    /*
    if (StartAddress == 0x08040000) { // 只在第一包的時候擦除
    HAL_FLASHEx_Erase(...);
    }

    它會檢查「這是不是第一包？」。如果是，才把整塊板子擦乾淨；
    後續的封包（例如第 2 到第 8 包）就直接接著寫下去。

    
    */

    // 逐字寫入 (32-bit Word)
    for (uint16_t i = 0; i < Length; i += 4) {
        uint32_t val = 0;
        memcpy(&val, &Data[i], 4);
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, StartAddress + i, val);
        if (status != HAL_OK) break;
    }

    HAL_FLASH_Lock();
    return status;
}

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
