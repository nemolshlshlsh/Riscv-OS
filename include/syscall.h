// include/syscall.h - 系统调用头文件
#ifndef SYSCALL_H
#define SYSCALL_H

#include "types.h"
#include "proc.h"

// 系统调用号定义
#define SYS_fork    1
#define SYS_exit    2
#define SYS_wait    3
#define SYS_pipe    4
#define SYS_read    5
#define SYS_write   6
#define SYS_close   7
#define SYS_kill    8
#define SYS_exec    9
#define SYS_open    10
#define SYS_mknod   11
#define SYS_unlink  12
#define SYS_fstat   13
#define SYS_link    14
#define SYS_mkdir   15
#define SYS_chdir   16
#define SYS_dup     17
#define SYS_getpid  18
#define SYS_sbrk    19
#define SYS_sleep   20
#define SYS_uptime  21
#define SYS_yield   22
#define SYS_setpriority 23
#define SYS_getpriority 24

// 系统调用表大小
#define NSYSCALLS   25

// 系统调用函数指针类型
typedef int (*syscall_func_t)(void);

// 系统调用描述符
struct syscall_desc {
    syscall_func_t func;    // 实现函数
    const char *name;       // 系统调用名称
    int arg_count;          // 参数个数
};

// 系统调用表
extern struct syscall_desc syscall_table[NSYSCALLS];

// 系统调用分发器
void syscall(void);

// 参数提取函数
int argint(int n, int *ip);
int argaddr(int n, uint64 *ip);
int argstr(int n, char *buf, int max);

// 用户内存访问函数
int copyout(pagetable_t pagetable, uint64 dstva, char *src, uint64 len);
int copyin(pagetable_t pagetable, char *dst, uint64 srcva, uint64 len);
int copyinstr(pagetable_t pagetable, char *dst, uint64 srcva, uint64 max);
int check_user_ptr(pagetable_t pagetable, uint64 ptr, uint64 size);

// 系统调用实现函数声明
int sys_fork(void);
int sys_exit(void);
int sys_wait(void);
int sys_pipe(void);
int sys_read(void);
int sys_write(void);
int sys_close(void);
int sys_kill(void);
int sys_exec(void);
int sys_open(void);
int sys_mknod(void);
int sys_unlink(void);
int sys_fstat(void);
int sys_link(void);
int sys_mkdir(void);
int sys_chdir(void);
int sys_dup(void);
int sys_getpid(void);
int sys_sbrk(void);
int sys_sleep(void);
int sys_uptime(void);
int sys_yield(void);
int sys_setpriority(void);
int sys_getpriority(void);

// 系统调用调试
void syscall_debug(int num, int result);
int syscall_trace_enabled(void);

#endif
