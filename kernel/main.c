// kernel/main.c
#include "riscv.h"
#include "types.h"
#include "param.h"
#include "memory.h"
#include "trap.h"
#include "proc.h"
#include "printf.h"

// 外部测试函数声明
extern void run_exp2_tests(void);
extern void run_exp3_tests(void);
extern void run_advanced_tests(void);
extern void run_interrupt_tests(void);
extern void run_process_tests(void);
extern void run_syscall_tests(void);
extern void test_filesystem(void);
extern void run_clear_screen_tests(void);
extern void test_priority_scheduling_system(void);
extern void run_parent_child_tests(void);

void test_stack(void) {
    volatile char *uart = (volatile char *)UART_BASE;
    *uart = 'T';  // 测试栈调用
}

void test_memory_allocation(void) {
    volatile char *uart = (volatile char *)UART_BASE;
    
    // 测试内存分配
    void *page1 = kalloc();
    void *page2 = kalloc();
    
    if(page1 && page2) {
        *uart = 'A';  // Allocation success
    } else {
        *uart = 'F';  // Allocation failed
    }
    
    // 释放内存
    if(page1) kfree(page1);
    if(page2) kfree(page2);
    
    *uart = '\n';
}

int main(void) {
    volatile char *uart = (volatile char *)UART_BASE;
    
    // 测试栈：调用函数（需要栈来保存返回地址）
    test_stack();
    *uart = '\n';
    
    // 初始化内存管理
    kinit();        // 初始化物理内存分配器
    *uart = 'K';    // Kalloc init
    *uart = '\n';
    
    kvminit();      // 创建内核页表
    *uart = 'V';    // VM init
    *uart = '\n';
    
    // 启用分页
    kvminithart();
    *uart = 'P';    // Paging enabled
    *uart = '\n';
    
    // 初始化中断系统
    trap_init();
    *uart = 'I';    // Interrupt init
    *uart = '\n';
    
    // 初始化进程系统
    procinit();
    *uart = 'P';    // Process init
    *uart = '\n';
    
    // 测试内存分配（在分页启用后）
    test_memory_allocation();
    
#ifdef EXP2_ONLY
    // 实验2：printf与清屏功能测试
    *uart = '2';  // Experiment 2
    *uart = '\n';
    run_exp2_tests();
#elif defined(EXP3_ONLY)
    // 实验3：页表与内存管理测试
    *uart = '3';  // Experiment 3
    *uart = '\n';
    run_exp3_tests();
#elif defined(EXP4_ONLY)
    // 实验4：中断处理与时钟管理测试
    *uart = '4';  // Experiment 4
    *uart = '\n';
    run_interrupt_tests();
#elif defined(EXP5_ONLY)
    // 实验5：进程管理与调度测试
    *uart = '5';  // Experiment 5
    *uart = '\n';
    run_process_tests();
#elif defined(EXP6_ONLY)
    // 实验6：系统调用测试
    *uart = '6';  // Experiment 6
    *uart = '\n';
    run_syscall_tests();
#elif defined(EXP7_ONLY)
    // 实验7：文件系统测试
    *uart = '7';  // Experiment 7
    *uart = '\n';
    test_filesystem();
#elif defined(CLEAR_SCREEN_TEST_ONLY)
    // 清屏功能专用测试
    *uart = 'C';  // Clear Screen Test
    *uart = '\n';
    run_clear_screen_tests();
#elif defined(ADVANCED_ONLY)
    // Advanced Experiment 3 Tests：重点展示进程调度
    *uart = 'A';  // Advanced tests
    *uart = '\n';
    run_advanced_tests();
#elif defined(PARENT_CHILD_TEST_ONLY)
    // 父进程-子进程测试
    *uart = 'P';  // Parent-Child Test
    *uart = '\n';
    run_parent_child_tests();
#else
    // 默认：运行所有测试
    // 运行高级功能测试
    *uart = 'A';  // Advanced tests
    *uart = '\n';
    run_advanced_tests();
    
    // 运行中断测试
    *uart = 'I';  // Interrupt tests
    *uart = '\n';
    run_interrupt_tests();
    
    // 运行进程管理测试
    *uart = 'P';  // Process tests
    *uart = '\n';
    run_process_tests();
    
    // 运行系统调用测试
    *uart = 'S';  // Syscall tests
    *uart = '\n';
    run_syscall_tests();
    
    // 运行文件系统测试
    *uart = 'F';  // Filesystem tests
    *uart = '\n';
    test_filesystem();
    
    // 运行优先级调度测试
    *uart = 'R';  // Priority scheduling tests
    *uart = '\n';
    test_priority_scheduling_system();
#endif
    
    // 等待中断
    *uart = 'W';  // Waiting
    *uart = '\n';
    
    // 输出当前时间信息
    *uart = 'T';  // Time
    *uart = 'I';  // Info
    *uart = '\n';
    
    // 启动调度器
    printf("Starting scheduler...\n");
    scheduler();  // 永不返回
}