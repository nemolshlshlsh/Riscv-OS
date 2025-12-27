// user/user.h - 用户态程序头文件
#ifndef USER_H
#define USER_H

#include "kernel/types.h"

// 系统调用声明
int fork(void);
int exit(int) __attribute__((noreturn));
int wait(int*);
int pipe(int*);
int read(int, void*, int);
int write(int, const void*, int);
int close(int);
int kill(int);
int exec(const char*, char**);
int open(const char*, int);
int mknod(const char*, short, short);
int unlink(const char*);
int fstat(int fd, void*);
int link(const char*, const char*);
int mkdir(const char*);
int chdir(const char*);
int dup(int);
int getpid(void);
char* sbrk(int);
int sleep(int);
int uptime(void);
int yield(void);

// 标准文件描述符
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

// 文件打开标志
#define O_RDONLY  0x000
#define O_WRONLY  0x001
#define O_RDWR    0x002
#define O_CREATE  0x200
#define O_TRUNC   0x400

// 工具函数
void printf(const char*, ...);
void fprintf(int, const char*, ...);
void exit(int) __attribute__((noreturn));
char* gets(char*, int max);
int stat(const char*, void*);
int atoi(const char*);
void* memmove(void*, const void*, int);
void* memset(void*, int, uint);
void* malloc(uint);
void free(void*);

#endif
