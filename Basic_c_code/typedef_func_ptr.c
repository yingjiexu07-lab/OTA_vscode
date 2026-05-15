/*
模擬電梯樓層控制器

電梯有兩層樓：一樓 (Floor1) 和 二樓 (Floor2)。
每一層樓都有一個對應的「動作函數」（例如：一樓會印出 "打開一樓鐵門"，二樓會印出 "打開二樓玻璃門"）。
你要使用 函數指標 來決定現在電梯停在哪，就執行哪層樓的動作。


*/

#include<stdio.h>

/*

型別定義（Type Definition）

定義一個函數指標型別，它不回傳值(void)，也不需要參數(void)

一般的變數宣告是：型別 + 名字  
int (型別) a (名字) ;

但函數指標的型別非常長，編譯器為了讓你一眼看出「這是一個函數」，所以強迫你把名字放在中間：
void (* (型別開始) pFloorAction (你的自定義型別名字) )(void) (型別結束) ;

typedef：這是一個宣告，告訴編譯器：「後面的這一串長相，以後請把它當成一個新的型別名稱」。

它只是一個「名字」。要等到你用這個名字去宣告變數時，那個變數才是指標。

這行程式碼是在跟編譯器簽合約：「以後看到 pFloorAction 這個字，就代表一個『長得像函數的地址』。」

我定義了一個『函數指標標籤』，這個標籤專門用來標記那些『無參數』且『無回傳』的動作。

*/

typedef void (*pFloorAction)(void);

void Action_F1(void) {
    printf("The elevator arrives at the 1st floor: Open the iron gate, welcome!\n");
}

void Action_F2(void) {
    printf("The elevator arrives at the 2nd floor: Open the glass door, and you'll find the office area.\n");
}

int main(void) {
    // 3. 宣告一個函數指標變數
    /*
    這時候的 current_floor 就是一個變數，它在記憶體裡佔了 4 個 Byte（在 32 位元的 STM32 中）。
    這 4 個 Byte 裡面存的就是某個函數的起始地址。
    
    */
    pFloorAction current_floor;
   
    printf("--- The elevator started running ---\n");

    // 4. 把一樓的地址給它
    current_floor = Action_F1;
    
    current_floor();


    // 6. 換成二樓的地址
    current_floor = Action_F2;
    
    current_floor();

    return 0;
}

/*
在 C 語言中，其實你寫 current_floor = Action_F1; 或是 current_floor = &Action_F1;
效果是一樣的。因為在 C 語言眼裡，函數的名字本身就是一個地址。


*/