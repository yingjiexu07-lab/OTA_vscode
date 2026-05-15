#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "你的Wi-Fi名稱";
const char* password = "你的Wi-Fi密碼";

//const 的核心作用：禁止修改

WebServer server(80);

/*
WebServer：這是型別（類別）。
它定義了一台網頁伺服器該有的功能（像是聽電話、回傳網頁、解析 URL）。
在 C++ 中，我們可以把 「資料」 和 「功能」 包在一起，變成一個 類別 (Class)。

server：這是你幫這個伺服器取的名字。

(80)：這是 Port（連接埠）。
80 是全世界通用、預設的 HTTP（網頁）連接埠。
當你在瀏覽器輸入 http://192.168.1.100 時，瀏覽器會自動預設你要找的是 80 號窗口。


*/

// 模擬一段 64 Byte 的新韌體數據 (這裡用 ASCII 測試)
uint8_t dummy_payload[64] = "OTA_DATA_TEST_FROM_ESP32_SUCCESS_2026_VERSION_1.0_STABLE_BUILD_";

/*
這段程式碼是在準備「一箱測試用的貨物」。
我們不可能一開始就傳送幾十 KB 的真實程式碼，所以我們先準備一個固定長度（64 位元組）的「假資料」來測試路徑是否通暢。

為什麼是 64？這跟我們之前在 STM32 端的設定有關。STM32 的 Write_Flash_Data 函式預期接收 64 Bytes。
對齊 (Alignment)：在 Flash 寫入中，通常以 4、8、64 或 128 為單位，這能確保寫入效率最高且不會出錯。
*/
void handleRoot() {
  String html = "<h1>STM32 OTA Controller</h1>";
  html += "<p><a href='/trigger'><button style='padding:20px'>1. Send Update Command (U)</button></a></p>";
  html += "<p><a href='/send_data'><button style='padding:20px'>2. Send 64B Firmware Block</button></a></p>";
  server.send(200, "text/html", html);
}

/*
C++ (Arduino)：提供了 String 類別。
你可以像用計算機一樣，直接用 + 或 += 來把文字「黏」在一起。

String html = "...";：建立一個字串容器，先把標題存進去。
<a href='/trigger'>：這是一個超連結。意思是你按下按鈕後，瀏覽器會去訪問 ESP32_IP/trigger 這個位址。
<button>：這只是讓它看起來像個可以按的按鈕。

server.send(200, "text/html", html);：
200：網頁成功的代碼（OK）。
"text/html"：告訴瀏覽器「這是一段網頁代碼，請把它渲染成漂亮的畫面」。
html：把剛才組合好的那一長串文字發送出去。

1、你在網頁上點了按鈕 1。
2、瀏覽器的網址列會變成 http://IP/trigger。
3、ESP32 的伺服器發現有人訪問 /trigger，就會去跑你寫好的另一個函式：handleTrigger()。

*/

void handleTrigger() {
  Serial2.write('U'); // 透過 UART2 發送 'U' 給 STM32
  server.send(200, "text/plain", "Command 'U' Sent to STM32!");
}



/*
Serial2.write('U'); (發送實體訊號)
ESP32 會從它的 TX2 引腳（通常是 Pin 17），噴出一串代表字元 'U' 的高低電位訊號。

.print('U') 會傳送 ASCII 字元。
.write('U') 也是傳送 ASCII，但 .write 通常用在傳送「原始資料（Binary Data）」或「單個位元組」，這在通訊協定中更為嚴謹。

當 ESP32 噴完 'U' 之後，它必須告訴你的手機瀏覽器：「事情辦好了！」
200：HTTP 狀態碼，代表「成功」。
"text/plain"：告訴瀏覽器「這是一段純文字」，不需要像剛才 handleRoot 那樣把它當成網頁來畫圖。

1、ESP32 執行 handleTrigger：發送 'U'。
2、STM32 (App 模式)：它的 HAL_UART_RxCpltCallback 接收到 'U' $\rightarrow$ 執行 SystemReset（自殺）。
3、STM32 (重啟中)：CPU 重新回到 Bootloader 位置。
4、STM32 (Bootloader)：進入那 3 秒鐘的等待，它看著串口心想：「有沒有人要我更新？」
5、準備就緒：這時 STM32 就在等你的下一個動作（按下網頁上的按鈕 2）。

*/

void handleSendData() {
  Serial2.write(dummy_payload, 64); // 發送 64 Byte 數據
  server.send(200, "text/plain", "64 Byte Payload Sent!");
}

/*
當你按下網頁上的第二個按鈕時，它負責把我們剛才準備好的那 64 位元組「假韌體」正式發貨。

Serial2.write(dummy_payload, 64);
.print() 會試著把資料當成「文字」來處理（它會尋找結尾符號 \0）。

.write(資料來源, 長度) 則是「二進制透傳」。它不管裡面是字母、數字還是亂碼，
它會死板板地從 dummy_payload 的第一個位元組開始，連續噴出 64 個位元組。

這剛好對應到你之前在 STM32 寫的：
HAL_UART_Receive(&huart1, upgrade_data, 64, 5000)。
ESP32 噴出 64 個，STM32 接收 64 個。數量必須完全精準對上，通訊才會成功。

為什麼要在 handleTrigger 之後才按這個？
第一步 (handleTrigger)：你送出 'U'，STM32 需要一點時間（幾百毫秒）來執行重置並進入 Bootloader 模式。
第二步 (handleSendData)：你按下這個按鈕。此時 STM32 的 Bootloader 已經「張開口袋」在等那 64 個位元組了。

如果你按太快（在 STM32 還沒重啟完成前就噴資料），STM32 會漏掉開頭的幾個字節，導致 Flash 寫入失敗或資料錯誤。

*/

void setup() {
  Serial.begin(115200);      // 電輸 Debug 用
  Serial2.begin(115200);     // 接 STM32 的 USART1 (TX=17, RX=16)

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: "); Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/trigger", handleTrigger);
  server.on("/send_data", handleSendData);
  server.begin();
}


/*
Serial：透過 USB 線傳回你的電腦，讓你能在「序列埠監控視窗」看到 "WiFi Connected" 這些字。
Serial2：這是 ESP32 的硬體串口（第 17 跟 16 腳）。它是專門用來跟 STM32「講悄悄話」的頻道。

WiFi.begin：像是在手機輸入 Wi-Fi 密碼。
while (...)：這是一個無窮迴圈，只要還沒連上，它每隔 0.5 秒就會在電腦螢幕印出一個點 .。
當你看到一串點點點後出現 WiFi Connected!，才代表 ESP32 拿到網路權限了。

server.on：設定「電話分機」
這是在幫剛才那位「管家（server）」設定分機表：

有人找「/」（首頁）  請轉接給 handleRoot 處理。
有人找「/trigger」  請轉接給 handleTrigger。
有人找「/send_data」 請轉接給 handleSendData。



*/
void loop() {
  server.handleClient();
}


//每跑一次 loop，它就會去問網路晶片：「喂！有人連進來網頁嗎？」
//如果有，它就會根據剛才設定的「分機表」去執行對應的函式。如果你忘了寫這行，你的網頁按鈕按下去會完全沒反應。