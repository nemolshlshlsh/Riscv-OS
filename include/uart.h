#ifndef UART_H
#define UART_H

#include "types.h"

// 硬件层函数
void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_puti(int num);
void uart_putx(u32 num);
char uart_getc(void);
int uart_data_ready(void);
void uartintr(void);

// Ctrl+C检测标志（外部声明）
extern volatile int uart_ctrlc_received;

// 同步UART函数
void uartputc_sync(int c);
void uartwrite(char buf[], int n);

#endif