#include <stdio.h>
#include <stdint.h>
#include <string.h> // memcpy 需要這個標頭檔

int main(void){

    uint8_t rx_buffer[8]={0x11, 0x22, 0x33, 0x44, 0xAA, 0xBB, 0xCC, 0xDD};

    uint32_t final_data = 0;

    memcpy(&final_data, rx_buffer + 4, 4);

    printf("Result: 0x%08X\r\n", final_data);
    return 0;
}



/*
rx_buffer：代表「第 0 格」的地址（也就是 0x11 的位置）。
rx_buffer + 1：代表「第 1 格」的地址（也就是 0x22 的位置）。
rx_buffer + 4：就是「第 4 格」（從 0 開始數，其實是第 5 個）的地址，也就是你要找的 0xAA 的起點。

*/


/*
memcpy 的功能是：「去某個門牌號碼，搬走連續幾個東西，塞到另一個門牌裡。」

memcpy(目的地地址, 來源地地址, 要搬幾個 Byte);

*/

/*
uint8_t
代表它佔用了 8 個位元 (bits)，也就是 1 個位元組 (1 Byte)。
_t：這只是一個慣例，代表這是一個 type（型別）。
數值範圍(十進制):0 ~ 255

uint32_t  
佔用4 Bytes
數值範圍(十進制):0 ~ 約 42 億

rx_buffer 裡面裝的是 8 個 uint8_t（8 塊小積木）。
final_data 是一個 uint32_t（一個大箱子，容量剛好等於 4 塊積木）。
這個動作就是把 4 塊小積木 拿過來，塞進一個大箱子 裡。

*/

/*
為什麼 uint32_t 印出來會變反的？ 0xDDCCBBAA
這是因為 STM32 使用 小端序 (Little-Endian)，
它習慣把「最後面的積木」放在「大箱子最前面的位址」。

*/