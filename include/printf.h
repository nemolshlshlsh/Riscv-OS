#ifndef PRINTF_H
#define PRINTF_H

#include "types.h"

// 格式化层函数
int printf(const char *fmt, ...);
int sprintf(char *buf, const char *fmt, ...);

// 内部函数声明
void printint(int64 num, int base, int sign);
void printuint(uint64 num, int base);
void printptr(uint64 ptr);
void printstr(const char *s);

#endif