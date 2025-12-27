#include "types.h"
#include "riscv.h"
#include "uart.h"
#include "printf.h"
#include <stdarg.h>  // 使用标准库

// 输出无符号整数
void printuint(uint64 num, int base) {
    char digits[] = "0123456789abcdef";
    char buf[64];
    int i = 0;
    
    if (num == 0) {
        uart_putc('0');
        return;
    }
    
    // 转换为字符串
    while (num > 0) {
        buf[i++] = digits[num % base];
        num /= base;
    }
    
    // 反向输出
    for (int j = i - 1; j >= 0; j--) {
        uart_putc(buf[j]);
    }
}

// 输出有符号整数
void printint(int64 num, int base, int sign) {
    if (sign && num < 0) {
        uart_putc('-');
        num = -num;
    }
    printuint((uint64)num, base);
}

// 输出指针
void printptr(uint64 ptr) {
    uart_puts("0x");
    printuint(ptr, 16);
}

// 输出字符串
void printstr(const char *s) {
    if (s == 0) {
        uart_puts("(null)");
        return;
    }
    uart_puts(s);
}

// 主printf函数
int printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);  // 使用标准库的va_start
    
    int count = 0;
    
    for (int i = 0; fmt[i]; i++) {
        if (fmt[i] != '%') {
            uart_putc(fmt[i]);
            count++;
            continue;
        }
        
        // 处理格式符
        i++;
        switch (fmt[i]) {
            case 'd':
            case 'i':
                printint(va_arg(ap, int), 10, 1);
                count++;
                break;
            case 'u':
                printuint(va_arg(ap, unsigned int), 10);
                count++;
                break;
            case 'x':
                printuint(va_arg(ap, unsigned int), 16);
                count++;
                break;
            case 'X':
                // 大写十六进制
                uart_puts("0X");
                printuint(va_arg(ap, unsigned int), 16);
                count++;
                break;
            case 'o':
                printuint(va_arg(ap, unsigned int), 8);
                count++;
                break;
            case 'b':
                printuint(va_arg(ap, unsigned int), 2);
                count++;
                break;
            case 's':
                printstr(va_arg(ap, char*));
                count++;
                break;
            case 'c':
                uart_putc(va_arg(ap, int));
                count++;
                break;
            case 'p':
                printptr(va_arg(ap, uint64));
                count++;
                break;
            case 'l':
                // 长整数支持
                if (fmt[i+1] == 'd') {
                    i++;
                    printint(va_arg(ap, long), 10, 1);
                } else if (fmt[i+1] == 'u') {
                    i++;
                    printuint(va_arg(ap, unsigned long), 10);
                } else if (fmt[i+1] == 'x') {
                    i++;
                    printuint(va_arg(ap, unsigned long), 16);
                } else {
                    uart_putc('%');
                    uart_putc(fmt[i]);
                    count += 2;
                }
                count++;
                break;
            case '%':
                uart_putc('%');
                count++;
                break;
            default:
                uart_putc('%');
                uart_putc(fmt[i]);
                count += 2;
                break;
        }
    }
    
    va_end(ap);  // 使用标准库的va_end
    return count;
}

// sprintf实现
int sprintf(char *buf, const char *fmt, ...) {
    (void)buf;
    (void)fmt;
    return 0;
}