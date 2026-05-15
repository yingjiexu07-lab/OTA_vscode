nclude "main.h"    // 這是 STM32 的核心標頭檔
#include <stdio.h>   // 為了使用 printf

// 這裡假設 huart1 是你設定好的串口 (例如連到 ESP32)
extern UART_HandleTypeDef huart1;


/*

為什麼要用 extern？
你的專案有很多個檔案：
main.c：主程式，這裡面定義了 UART_HandleTypeDef huart1;（也就是真正挖出一個記憶體空間來放這台 UART 的設定）。
stm32f4xx_it.c：處理中斷的檔案，它也需要用到 huart1 來幫你收資料。
如果你在兩個檔案都寫 UART_HandleTypeDef huart1;，編譯器會生氣地說：「重複定義！到底哪一個才是真的？」

果你在另一個檔案寫 extern UART_HandleTypeDef huart1;，你是在告訴編譯器：
「這台 huart1 機器已經在別的地方（通常是 main.c）定義好了，我這裡只是要引用它，不要幫我挖新的記憶體空間，去幫我把那個正牌的找出來就好！」



*/

int main(void) {
    // 1. 硬體初始化 (這在實戰中由 CubeMX 產生)
    HAL_Init();
    
    // 2. 宣告一個 1 Byte 的收件箱
    uint8_t cmd = 0;

    // 3. 進入無窮迴圈，讓通信員不斷工作
    while (1) {
        // 呼叫 HAL 函式：這是在「使用」庫，不是「定義」庫
        // 參數：(哪個串口, 資料放哪裡, 收幾個, 等多久)
        // HAL_MAX_DELAY 代表：沒收到就不准下班，給我死等！
        if (HAL_UART_Receive(&huart1, &cmd, 1, HAL_MAX_DELAY) == HAL_OK) {
            
            // 收到指令後，開始判斷
            //switch ( 這裡放你要檢查的變數 )
            switch (cmd) {
                case 'R': // 如果收到字元 'R'
                    // 讓 GPIOD 的 12 號腳位變高電位 (亮燈)
                    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
                    printf("Received R: Red LED ON\r\n");
                    break;

                case 'G': // 如果收到字元 'G'
                    // 讓 GPIOD 的 12 號腳位變低電位 (熄燈)
                    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
                    printf("Received G: Green LED OFF\r\n");
                    break;

                case 'A': // 如果收到字元 'A' (Abort/中止)
                    printf("Received A: System Halted!\r\n");
                    // 進入死亡迴圈，程式會卡在這裡，除非按 Reset
                    while(1); 
                    break;

                default:
                    // 收到其他看不懂的暗號
                    printf("Unknown Command: %c\r\n", cmd);
                    break;
            }
        }
    }
}


/*

1. 單晶片永遠不會「下班」
在電腦（Windows/Mac）上，你關掉一個視窗，程式就結束並回到桌面。但在 STM32 裡，沒有桌面。
如果 CPU 執行完最後一行程式碼，它會繼續往記憶體的下一個位址讀取。
下一個位址可能是一堆亂碼（垃圾資料），CPU 會把這些亂碼當成指令來執行，這會導致跑飛
所以，我們必須給 CPU 一個「無意義但安全的跑步機」，讓它在那裡空轉，不要亂跑。

2. 為了「凍結」當前的狀態
進入 while(1); 的那一刻，對這台機器來說就像是時間停止了：
它不會再去檢查感測器。它不會再去接收新的 UART 指令。
它會維持最後一個動作（例如：如果紅燈亮著，它就永遠亮著）。

這在 「安全中止（Abort）」 的場景中非常重要。比如：如果你發現馬達轉太快快失控了，
你發送 'A' 讓程式進入死迴圈，這能確保程式不會「不小心」又跑回去啟動馬達。



/*

在 switch 的世界裡，break 的作用是 「跳出這台分揀機，回到原本的生活」。
當 default 執行完 printf 和 break 之後，
程式會跳出整個 switch 的大括號，然後繼續執行 while(1) 迴圈裡的下一行程式碼。


如果你忘了寫 break，程式跑完 default 的內容：
它會「順便」滑進下一個 case（如果有話），或是直接結束。



*/