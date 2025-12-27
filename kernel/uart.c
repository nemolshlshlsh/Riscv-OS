#include "types.h"
#include "riscv.h"

// UART 16550寄存器定义
#define UART_BASE      0x10000000
#define UART_THR       (UART_BASE + 0x00)  // 发送保持寄存器
#define UART_RHR       (UART_BASE + 0x00)  // 接收保持寄存器（与THR共用地址）
#define UART_LSR       (UART_BASE + 0x05)  // 线路状态寄存器
#define UART_LCR       (UART_BASE + 0x03)  // 线路控制寄存器
#define UART_FCR       (UART_BASE + 0x02)  // FIFO控制寄存器
#define UART_IER       (UART_BASE + 0x01)  // 中断使能寄存器

// LSR位定义
#define LSR_THRE       0x20  // 发送保持寄存器空
#define LSR_RX_READY   0x01  // 接收数据就绪

// Ctrl+C检测标志
volatile int uart_ctrlc_received = 0;

// 串口初始化
void uart_init(void) {
    // 启用FIFO
    *(volatile u8*)UART_FCR = 0x01;
    
    // 设置数据格式：8位数据，1位停止位，无奇偶校验
    *(volatile u8*)UART_LCR = 0x03;
    
    // 启用接收中断（RDA - Received Data Available）
    *(volatile u8*)UART_IER = 0x01;  // 使能接收中断
}

// 输出一个字符
void uart_putc(char c) {
    // 等待发送保持寄存器空
    while ((*(volatile u8*)UART_LSR & LSR_THRE) == 0);
    
    // 发送字符
    *(volatile u8*)UART_THR = c;
}

// 输出字符串
void uart_puts(const char *s) {
    while (*s) {
        uart_putc(*s++);
    }
}

// 输出数字（十进制）
void uart_puti(int num) {
    if (num == 0) {
        uart_putc('0');
        return;
    }
    
    if (num < 0) {
        uart_putc('-');
        num = -num;
    }
    
    char buffer[32];
    int i = 0;
    
    while (num > 0) {
        buffer[i++] = '0' + (num % 10);
        num /= 10;
    }
    
    // 反向输出
    for (int j = i - 1; j >= 0; j--) {
        uart_putc(buffer[j]);
    }
}

// 输出十六进制数字
void uart_putx(u32 num) {
    if (num == 0) {
        uart_puts("0x0");
        return;
    }
    
    uart_puts("0x");
    
    char buffer[32];
    int i = 0;
    
    while (num > 0) {
        int digit = num % 16;
        if (digit < 10) {
            buffer[i++] = '0' + digit;
        } else {
            buffer[i++] = 'a' + (digit - 10);
        }
        num /= 16;
    }
    
    // 反向输出
    for (int j = i - 1; j >= 0; j--) {
        uart_putc(buffer[j]);
    }
}

// 读取一个字符（阻塞式）
char uart_getc(void) {
    // 等待接收数据就绪
    while ((*(volatile u8*)UART_LSR & LSR_RX_READY) == 0);
    
    // 从接收保持寄存器读取字符
    return *(volatile u8*)UART_RHR;
}

// 检查是否有数据可读（非阻塞）
int uart_data_ready(void) {
    return (*(volatile u8*)UART_LSR & LSR_RX_READY) != 0;
}

// UART中断处理函数
void uartintr(void) {
    // 处理所有待接收的字符
    while (uart_data_ready()) {
        char c = uart_getc();
        
        // 检测Ctrl+C (ASCII码 3)
        if (c == 3) {
            uart_ctrlc_received = 1;
            // 回显提示信息
            uart_puts("\r\n^C - Interrupt received! Shutting down...\r\n");
        } else {
            // 回显其他字符（可选）
            // uart_putc(c);
        }
    }
}
