// include/proc.h - 进程管理头文件
#ifndef PROC_H
#define PROC_H

#include "types.h"
#include "riscv.h"
#include "spinlock.h"
#include "memory.h"

// 进程状态定义
enum procstate {
    UNUSED,     // 未使用
    USED,       // 已分配但未初始化
    SLEEPING,   // 睡眠中
    RUNNABLE,   // 可运行
    RUNNING,    // 正在运行
    ZOMBIE      // 僵尸进程
};

// 上下文结构体 - 保存进程切换时需要保存的寄存器
struct context {
    uint64 ra;   // 返回地址
    uint64 sp;   // 栈指针
    // 被调用者保存寄存器
    uint64 s0;   // 保存寄存器s0
    uint64 s1;   // 保存寄存器s1
    uint64 s2;   // 保存寄存器s2
    uint64 s3;   // 保存寄存器s3
    uint64 s4;   // 保存寄存器s4
    uint64 s5;   // 保存寄存器s5
    uint64 s6;   // 保存寄存器s6
    uint64 s7;   // 保存寄存器s7
    uint64 s8;   // 保存寄存器s8
    uint64 s9;   // 保存寄存器s9
    uint64 s10;  // 保存寄存器s10
    uint64 s11;  // 保存寄存器s11
};

// 进程结构体
struct proc {
    struct spinlock lock;        // 进程锁
    enum procstate state;        // 进程状态
    void *chan;                  // 等待通道
    int killed;                  // 是否被杀死
    int xstate;                  // 退出状态
    int pid;                     // 进程ID
    struct proc *parent;         // 父进程指针
    pagetable_t pagetable;       // 用户页表
    struct trapframe *trapframe; // 陷阱帧
    struct context context;      // 调度上下文
    char name[16];               // 进程名称
    uint64 kstack;               // 内核栈地址
    uint64 ustack;               // 用户栈地址
    uint64 entry;                // 程序入口地址
    uint64 size;                 // 进程大小
    uint64 created_time;         // 创建时间
    uint64 cpu_time;             // CPU时间（以ticks为单位）
    uint64 start_ticks;          // 开始运行时的ticks
    uint64 timeslice_used;       // 当前时间片已使用的时间
    uint64 last_boost_time;      // 上次优先级提升的时间
    int priority;                // 当前优先级（动态调整）
    int base_priority;           // 基础优先级（用户设置的优先级）
};

// CPU结构体
struct cpu {
    struct proc *proc;           // 当前运行的进程
    struct context context;      // CPU上下文
    int noff;                    // 中断嵌套深度
    int intena;                  // 中断使能状态
};

// 进程管理常量
#define NPROC         64         // 最大进程数
#define MAXPRIORITY   10         // 最大优先级
#define MINPRIORITY   1          // 最小优先级
#define DEFAULT_PRIORITY 5       // 默认优先级
#define TIMESLICE     10         // 时间片大小（ticks）
#define PRIORITY_BOOST_INTERVAL 100  // 优先级提升间隔（ticks）

// 进程管理函数声明
void procinit(void);                    // 初始化进程系统
struct proc* allocproc(void);           // 分配进程结构
void freeproc(struct proc *p);          // 释放进程资源
int fork(void);                         // 创建子进程
void exit(int status);                  // 退出当前进程
int wait(int *status);                  // 等待子进程
void yield(void);                       // 主动让出CPU
void scheduler(void);                   // 调度器
void sched(void);                       // 调度切换
void swtch(struct context *old, struct context *new); // 上下文切换
int growproc(int n);                    // 增长进程内存

// 进程查找函数
struct proc* myproc(void);              // 获取当前进程
struct cpu* mycpu(void);                // 获取当前CPU
struct proc* getproc(int pid);          // 根据PID获取进程

// 进程状态管理
void wakeup(void *chan);                // 唤醒等待进程
void sleep(void *chan, struct spinlock *lk); // 睡眠等待

// 进程统计
void procstats(void);                   // 显示进程统计信息
int getproccount(void);                 // 获取进程数量

// 系统调用接口
int sys_fork(void);                     // fork系统调用
int sys_exit(void);                     // exit系统调用
int sys_wait(void);                     // wait系统调用
int sys_getpid(void);                   // getpid系统调用
int sys_yield(void);                    // yield系统调用

#endif // PROC_H
