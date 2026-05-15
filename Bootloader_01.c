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

#define APP_ADDRESS 0x08008000
typedef void(*pFunction)(void);

#define FLASH_SECTOR_OTA FLASH_SECTOR_6  // 假設更新包放在 Sector 6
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

/*
在 C 語言中，名字左邊的那個東西，永遠是「它會回傳什麼」
回傳值型別 + 名字 + (參數列表) + ;  這就是一個函式宣告
會回傳以下：

typedef enum {
  HAL_OK       = 0x00U,  // 成功
  HAL_ERROR    = 0x01U,  // 錯誤
  HAL_BUSY     = 0x02U,  // 忙碌中
  HAL_TIMEOUT  = 0x03U   // 超時
} HAL_StatusTypeDef;


*/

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

  // 變數宣告區，用來宣告區域變數（Local Variables）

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

  //初始化與啟動區，在硬體初始化之後，但在進入 while(1) 無窮迴圈之前。

  printf("\r\n[Bootloader] System Start...\r\n");

  // --- 第一步：慢閃 3 下 (代表 Bootloader 正在執行) ---
  for(int i=0; i<6; i++) {
      HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
      HAL_Delay(100);
  }




  //接收來自 Wi-Fi 的封包
  uint8_t ota_flag = 0;

  //這個 ota_flag 只有在 Bootloader 啟動的那幾秒鐘有用（用來判斷要不要進入更新模式）。一旦跳轉到 App，這個變數就消失了。


  printf("[Bootloader] Checking for OTA Command (Wait 3s)...\r\n");
  

  

  // 優化點：縮短等待時間到 3 秒，只要收到 'U' 就進入接收模式
  if (HAL_UART_Receive(&huart1, &ota_flag, 1, 3000) == HAL_OK && ota_flag == 'U') {
    printf("[Bootloader] Entering OTA Update Mode...\r\n");
    
    uint8_t upgrade_data[64]; // 假設一次接收一小塊資料

    if (HAL_UART_Receive(&huart1, upgrade_data, 64, 5000) == HAL_OK) {
        printf("[Bootloader] Writing payload to Flash...\r\n");
        if (Write_Flash_Data(0x08040000, upgrade_data, 64) == HAL_OK) {
            printf("[Bootloader] Update Complete! Rebooting...\r\n");
            HAL_Delay(500);
            HAL_NVIC_SystemReset();
        }
    }
} else {
    // 沒收到指令，直接跳轉 App
    printf("[Bootloader] No update request. Jumping to Application...\r\n");
    HAL_Delay(10);
    Jump_To_App();


    /*
    
    HAL_NVIC_SystemReset() 就像是電腦的「強制重啟鍵」
    雖然這個函式開頭是 HAL_（代表硬體抽象層），但它最終是去呼叫 ARM Cortex-M 核心內部的一個指令。
    它會向核心的「應用中斷與重置控制暫存器 (AIRCR)」寫入一個特定的密碼（VECTKEY）。
    CPU 會觸發一個系統層級的重置，這會讓所有的硬體暫存器（GPIO、UART、DMA 等）全部恢復到預設狀態，並重新從 0x00000000 地址開始讀取開機流程。

    當你剛把 64 Byte 的新程式寫進 Flash，系統的狀態可能有點混亂
    這時候執行重啟，能確保系統以最乾淨的狀態重新開機，讓警衛（Bootloader）重新判斷一次要不要進 App。

    執行 SystemReset 是很粗魯的，所以通常會先延遲一下
    這是為了讓最後一串 printf 訊息有時間傳到電腦上，不然你還沒看到 "Update Complete!" 系統就重開了。

    */
}


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {



    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }

  //如果程式意外跳出無窮迴圈時的善後工作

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

//自定義函式與回調區，用來寫你自定義的函式內容，或是寫 中斷回調函式 (Callback)

int __io_putchar(int ch) {
    HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}




HAL_StatusTypeDef Write_Flash_Data(uint32_t StartAddress, uint8_t *Data, uint16_t Length) {
    HAL_StatusTypeDef status; 


    //HAL_StatusTypeDef 是型別（Type）
    //status 是變數名字
    //我們需要一個地方記錄：「剛才那步到底有沒有做好？」

    HAL_FLASH_Unlock(); // 1. 解鎖 Flash

    // --- 擦除 Sector 6 (對應 0x08040000) ---
    FLASH_EraseInitTypeDef EraseInitStruct;
    uint32_t SectorError;
    EraseInitStruct.TypeErase     = FLASH_TYPEERASE_SECTORS; // 按「區塊」擦除
    EraseInitStruct.Sector        = FLASH_SECTOR_6;          // 指定擦除第 6 區
    EraseInitStruct.NbSectors     = 1;                       // 只擦一個區塊
    EraseInitStruct.VoltageRange  = FLASH_VOLTAGE_RANGE_3;   // 設定工作電壓


    /*
    這是一個結構變數的宣告與設定
    
    FLASH_EraseInitTypeDef：這是型別（綽號）。
    它原本的真名可能是 struct FLASH_EraseInitTypeDef_t，但被 typedef 簡化了。
    EraseInitStruct：這是你幫這「（變數）」取的名字。


    uint32_t SectorError; 是一個「額外的保險」。
    擦除 Flash 是很費力的工作。如果一次要擦好幾個區塊，萬一中間擦失敗了，
    硬體會把「哪一區出錯」的編號寫進這個 SectorError 變數裡，方便你檢查。

    */


    // 3. 正式擦除：這一步會把該區域全部變為 0xFF

    if (HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError) != HAL_OK) {
        HAL_FLASH_Lock();
        return HAL_ERROR; // 如果擦除失敗就回報錯誤，並結束整個Write_Flash_Data 函式。
    }

    /*

    為什麼要給地址 & ？ 因為 SectorError 這個變數原本是空的，函式執行完後，
    會直接去這個地址「寫入」錯誤訊息。如果不給 &，函式就沒辦法把結果寫回你的變數裡。
    

    HAL_FLASH_Lock() 既然都失敗了，為了安全起見，趕快把保險箱鎖上，防止後面的程式亂搞。
    
    */


    // ------------------------------------------

    // 2. 逐字寫入 (STM32F4 支援以 Word 寫入)
    for (uint16_t i = 0; i < Length; i += 4) {
        // 將 uint8 陣列組合成 32-bit 資料
        uint32_t data_to_write = 0;
        memcpy(&data_to_write, &Data[i], sizeof(uint32_t));

        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, StartAddress + i, data_to_write);
        if (status != HAL_OK) break;
    }

    HAL_FLASH_Lock(); // 3. 不管成功還是失敗都重新上鎖
    return status;
}

/*

你的資料原本是像「小積木」一樣的 uint8_t (1 byte)，
但 STM32 寫入 Flash 最有效率的方式是「大積木」 uint32_t (4 bytes)。

i += 4  一次搬 4 塊，所以每次前進 4 步。

uint32_t data_to_write = 0; 這是在準備一個能裝下 4 個 Byte 的「大箱子」。

*/

/*
memcpy(&data_to_write, &Data[i], sizeof(uint32_t));

Data[i]：這是你收到的原始資料（小積木）。
memcpy：它是「記憶體拷貝」。它會從 Data[i] 開始，連續抓 4 個 Byte，塞進 data_to_write 這個大箱子裡。

*/

/*
HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, ...)，這是真正的寫入動作。

FLASH_TYPEPROGRAM_WORD：告訴硬體：「我要寫入一個 Word（也就是 32 位元）」。

StartAddress + i：這是門牌號碼。每次 i 增加 4，門牌就會往後移 4 格，確保資料不會重疊。

data_to_write：把剛才捆好的那 4 個 Byte 寫進去。

*/


/*
雖然在 OTA 傳輸中我們通常會固定封包大小（如 64 或 128 Byte，都是 4 的倍數），但
如果真的遇到不規律的長度，我們會改用 FLASH_TYPEPROGRAM_BYTE 來寫入
或者是手動補齊（Padding）到 4 的倍數。

*/


void Jump_To_App(void) {
    uint32_t jump_addr = *(volatile uint32_t*)(APP_ADDRESS + 4);
    pFunction Jump = (pFunction)jump_addr;

    // --- 安全優化：跳轉前一定要做的三件事 ---
    
    // 1. 檢查堆疊指標 (MSP) 是否合理 (是否在 RAM 範圍內)
    if ((*(volatile uint32_t*)APP_ADDRESS & 0x2FF00000) == 0x20000000) {
        
        // 2. 關閉所有中斷，防止跳轉到一半被干擾
        __disable_irq();

        // 3. 關閉 Systick 定時器 (HAL 庫預設會開著它)
        SysTick->CTRL = 0;
        SysTick->LOAD = 0;
        SysTick->VAL  = 0;

        // 4. 設定 MSP 並跳轉
        __set_MSP(*(volatile uint32_t*)APP_ADDRESS);
        Jump();
    } else {
        printf("[Error] Invalid App found at 0x%08X\r\n", (unsigned int)APP_ADDRESS);
        // 如果 App 是壞的，可以選擇停在這裡或報警
        while(1); 
    }
}

/*
它的工作：安全地關掉警衛室（Bootloader），把控制權交給住戶（App）。

APP_ADDRESS + 4  
在 STM32 的規則裡，App 區域的開頭（0x08008000）放的是堆疊指標，
而緊接著的 4 個位元組（0x08008004）放的就是 App 的程式起點（Reset Vector）。

if ((*(volatile uint32_t*)APP_ADDRESS & 0x2FF00000) == 0x20000000)
在跳轉前，先看一眼 App 的第一行是不是指向 RAM。如果是，代表這是一個正常的 App；
如果不是，代表那是個空殼，跳過去會直接當機。


__set_MSP：設定主堆疊指標（Main Stack Pointer）。
這就像是重新設定 App 的記憶體邊界。

Jump()：按下遙控器！CPU 瞬間移動到 App 的起點，開始執行 main()。

如果執行了 Jump()，CPU 就永遠不會回來 Jump_To_App 了。
這就是為什麼後面的 while(1) 只有在「檢查失敗」時才會跑。


地址:0x08008000 存放內容:0x200xxxxx (MSP) 是 CPU 用來記錄「現在程式用到哪裡」的指標。
地址:0x08008004 存放內容:0x0800xxxx (Reset Vector) App 的第一行指令地址

在 C 語言中，雙底線 __ 開頭通常代表這是一個 「編譯器內建函式 (Intrinsic Function)」。
它們是直接對應到 ARM CPU 核心的特殊硬體指令。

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
