#include <WiFi.h>
#include <WebServer.h>

// --- 設定區 ---
const char* ssid = "你的Wi-Fi名稱";
const char* password = "你的Wi-Fi密碼";
WebServer server(80);

// 模擬一個 1KB (1024 Bytes) 的韌體檔案包
uint8_t firmware_bundle[1024];

void setup() {
  Serial.begin(115200);   // USB 除錯用
  Serial2.begin(115200);  // 接 STM32 USART1 (TX=17, RX=16)

  // 模擬填充一些資料到韌體包裡
  for(int i=0; i<1024; i++) { firmware_bundle[i] = (uint8_t)(i % 256); }

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\n[ESP32] WiFi Connected!");
  Serial.print("[ESP32] IP Address: "); Serial.println(WiFi.localIP());

  setupServer();
  server.begin();
}

void sendFirmware() {
  // 1. 發送觸發字元 'U'，讓 STM32 從 App 跳轉到 Bootloader
  Serial.println("[ESP32] Sending Trigger Command 'U'...");
  Serial2.write('U');
  
  // 2. 等待 STM32 啟動並進入接收模式 (給它 2 秒緩衝)
  delay(2000); 

  int chunkSize = 128;
  int totalSize = 1024;
  int totalChunks = totalSize / chunkSize;

  Serial.println("[ESP32] Starting Multi-chunk Transmission...");

  for (int i = 0; i < totalChunks; i++) {
    // 指向當前要傳送的分段位置
    uint8_t* current_ptr = firmware_bundle + (i * chunkSize);
    
    // 透過 UART 發送 128 Bytes
    Serial2.write(current_ptr, chunkSize);
    
    Serial.printf("[ESP32] Progress: Chunk %d/%d Sent.\n", i + 1, totalChunks);
    
    // 重要：等待 STM32 將資料寫入 Flash (Flash 寫入比傳輸慢)
    // 這是論文中「同步機制」的關鍵數據
    delay(500); 
  }

  Serial.println("[ESP32] All Data Sent Successfully!");
  server.send(200, "text/plain", "Firmware Transmission Finished!");
}

void setupServer() {
  server.on("/", []() {
    String html = "<h1>ESP32 OTA Dashboard</h1>";
    html += "<p>Status: Ready to update STM32</p>";
    html += "<button onclick=\"location.href='/update'\" style='width:200px;height:50px'>START FULL UPDATE</button>";
    server.send(200, "text/html", html);
  });

  server.on("/update", []() {
    sendFirmware();
  });
}

void loop() {
  server.handleClient();
}