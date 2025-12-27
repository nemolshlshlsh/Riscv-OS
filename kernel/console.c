#include "types.h"
#include "riscv.h"
#include "uart.h"
#include "console.h"

// 清屏功能
void clear_screen(void) {
    // 发送ANSI转义序列清屏
    uart_puts("\033[2J");  // 清除整个屏幕
    uart_puts("\033[H");   // 光标回到左上角
}

// 光标定位
void goto_xy(int x, int y) {
    uart_puts("\033[");
    uart_puti(y);
    uart_puts(";");
    uart_puti(x);
    uart_puts("H");
}

// 清除当前行
void clear_line(void) {
    uart_puts("\033[K");  // 清除当前行
}

// 设置颜色
void set_color(int color) {
    uart_puts("\033[3");
    uart_puti(color);
    uart_puts("m");
}