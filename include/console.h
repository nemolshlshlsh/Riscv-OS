#ifndef CONSOLE_H
#define CONSOLE_H

#include "types.h"

// 控制台层函数
void console_putc(char c);
void console_puts(const char *s);

// 清屏和显示控制
void clear_screen(void);
void clear_line(void);
void goto_xy(int x, int y);
void set_color(int color);

// 颜色定义
#define COLOR_BLACK   0
#define COLOR_RED     1
#define COLOR_GREEN   2
#define COLOR_YELLOW  3
#define COLOR_BLUE    4
#define COLOR_MAGENTA 5
#define COLOR_CYAN    6
#define COLOR_WHITE   7

#endif