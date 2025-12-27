#ifndef TRAP_H
#define TRAP_H

#include "types.h"

// 陷阱帧结构体 - 保存中断/异常时的寄存器状态
struct trapframe {
    // 通用寄存器
    uint64 kernel_satp;   // 内核页表地址
    uint64 kernel_sp;     // 内核栈指针
    uint64 kernel_trap;   // 内核陷阱处理函数地址
    uint64 epc;           // 异常程序计数器
    uint64 kernel_hartid; // 内核hart ID
    
    // 保存的寄存器
    uint64 ra;
    uint64 sp;
    uint64 gp;
    uint64 tp;
    uint64 t0;
    uint64 t1;
    uint64 t2;
    uint64 s0;
    uint64 s1;
    uint64 a0;
    uint64 a1;
    uint64 a2;
    uint64 a3;
    uint64 a4;
    uint64 a5;
    uint64 a6;
    uint64 a7;
    uint64 s2;
    uint64 s3;
    uint64 s4;
    uint64 s5;
    uint64 s6;
    uint64 s7;
    uint64 s8;
    uint64 s9;
    uint64 s10;
    uint64 s11;
    uint64 t3;
    uint64 t4;
    uint64 t5;
    uint64 t6;
};

// 中断处理函数类型
typedef void (*interrupt_handler_t)(void);

// 中断处理框架函数
void trap_init(void);
void trap_handler(struct trapframe *tf);
void kerneltrap(struct trapframe *tf);

// 中断向量表管理
int register_interrupt(int irq, interrupt_handler_t handler, int priority, const char *name);
void enable_interrupt(int irq);
void disable_interrupt(int irq);

// 中断控制函数
void intr_on(void);
void intr_off(void);
int intr_get(void);

// 时钟中断处理
void timer_interrupt(void);
void timer_init(void);

// 异常处理函数
void handle_exception(struct trapframe *tf);
void handle_syscall(struct trapframe *tf);

// 外部汇编函数
extern void kernelvec(void);
extern void timervec(void);

// 外部变量声明
extern uint ticks;                    // 系统时钟滴答计数
extern struct spinlock tickslock;     // 保护ticks的锁

// 测试函数
void run_exp4_tests(void);

#endif
