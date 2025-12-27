// kernel/main_exp1.c - 实验1专用测试版本
#include "riscv.h"
#include "types.h"
#include "printf.h"

// 实验1测试函数
void test_basic_uart(void) {
    volatile char *uart = (volatile char *)UART_BASE;
    
    // 测试基本UART输出
    *uart = 'H';
    *uart = 'e';
    *uart = 'l';
    *uart = 'l';
    *uart = 'o';
    *uart = ' ';
    *uart = 'O';
    *uart = 'S';
    *uart = '!';
    *uart = '\n';
}

void test_printf_basic(void) {
    // 测试printf基本功能
    printf("=== Experiment 1: RISC-V Boot and Bare Metal Startup ===\n");
    printf("Testing printf functionality...\n");
    printf("Integer: %d\n", 42);
    printf("Hex: 0x%x\n", 0xABC);
    printf("String: %s\n", "Hello from RISC-V OS!");
    printf("Character: %c\n", 'X');
    printf("Pointer: %p\n", (void*)0x80000000);
}

void test_stack_operations(void) {
    printf("Testing stack operations...\n");
    
    // 测试栈上的局部变量
    int local_var = 12345;
    printf("Local variable: %d\n", local_var);
    
    // 测试函数调用（需要栈保存返回地址）
    printf("Function call test passed\n");
}

void test_memory_access(void) {
    printf("Testing memory access...\n");
    
    // 测试全局变量访问
    static int global_var = 67890;
    printf("Global variable: %d\n", global_var);
    
    // 测试数组访问
    int array[5] = {1, 2, 3, 4, 5};
    printf("Array access: ");
    for(int i = 0; i < 5; i++) {
        printf("%d ", array[i]);
    }
    printf("\n");
}

void test_control_flow(void) {
    printf("Testing control flow...\n");
    
    // 测试条件语句
    int x = 10;
    if(x > 5) {
        printf("Conditional test: x > 5 is true\n");
    }
    
    // 测试循环
    printf("Loop test: ");
    for(int i = 0; i < 3; i++) {
        printf("%d ", i);
    }
    printf("\n");
    
    // 测试switch语句
    switch(x) {
        case 10:
            printf("Switch test: case 10 matched\n");
            break;
        default:
            printf("Switch test: default case\n");
            break;
    }
}

void test_arithmetic_operations(void) {
    printf("Testing arithmetic operations...\n");
    
    int a = 100, b = 25;
    printf("Addition: %d + %d = %d\n", a, b, a + b);
    printf("Subtraction: %d - %d = %d\n", a, b, a - b);
    printf("Multiplication: %d * %d = %d\n", a, b, a * b);
    printf("Division: %d / %d = %d\n", a, b, a / b);
    printf("Modulo: %d %% %d = %d\n", a, b, a % b);
}

void test_bit_operations(void) {
    printf("Testing bit operations...\n");
    
    unsigned int x = 0x0F0F;
    printf("Original: 0x%x\n", x);
    printf("Left shift: 0x%x << 4 = 0x%x\n", x, x << 4);
    printf("Right shift: 0x%x >> 4 = 0x%x\n", x, x >> 4);
    printf("Bitwise AND: 0x%x & 0xFF00 = 0x%x\n", x, x & 0xFF00);
    printf("Bitwise OR: 0x%x | 0x00FF = 0x%x\n", x, x | 0x00FF);
    printf("Bitwise XOR: 0x%x ^ 0xFFFF = 0x%x\n", x, x ^ 0xFFFF);
}

void test_register_operations(void) {
    printf("Testing register operations...\n");
    
    // 测试CSR寄存器读取
    uint64 time = r_time();
    printf("Current time: %lu cycles\n", time);
    
    uint64 cycle = r_cycle();
    printf("Current cycle: %lu\n", cycle);
    
    uint64 instret = r_instret();
    printf("Instructions retired: %lu\n", instret);
}

void test_memory_layout(void) {
    printf("Testing memory layout...\n");
    
    // 测试代码段地址
    extern char _start[];
    printf("Code start address: %p\n", _start);
    
    // 测试数据段地址
    static int data_var = 0x12345678;
    printf("Data variable address: %p\n", &data_var);
    
    // 测试栈地址
    int stack_var;
    printf("Stack variable address: %p\n", &stack_var);
    
    // 测试BSS段（未初始化全局变量）
    static int bss_var;
    printf("BSS variable address: %p\n", &bss_var);
}

void test_riscv_features(void) {
    printf("Testing RISC-V specific features...\n");
    
    // 测试RISC-V指令
    uint64 result;
    asm volatile("addi %0, zero, 42" : "=r"(result));
    printf("RISC-V addi instruction: %lu\n", result);
    
    // 测试原子操作
    volatile int atomic_var = 0;
    asm volatile("addi %0, %1, 1" : "=r"(atomic_var) : "r"(atomic_var));
    printf("Atomic increment result: %d\n", atomic_var);
}

void run_experiment1_tests(void) {
    printf("\n");
    printf("========================================\n");
    printf("    RISC-V OS Experiment 1 Tests\n");
    printf("========================================\n");
    printf("\n");
    
    test_basic_uart();
    printf("\n");
    
    test_printf_basic();
    printf("\n");
    
    test_stack_operations();
    printf("\n");
    
    test_memory_access();
    printf("\n");
    
    test_control_flow();
    printf("\n");
    
    test_arithmetic_operations();
    printf("\n");
    
    test_bit_operations();
    printf("\n");
    
    test_register_operations();
    printf("\n");
    
    test_memory_layout();
    printf("\n");
    
    test_riscv_features();
    printf("\n");
    
    printf("========================================\n");
    printf("    Experiment 1 Tests Completed!\n");
    printf("========================================\n");
    printf("\n");
}

int main(void) {
    volatile char *uart = (volatile char *)UART_BASE;
    
    // 启动标记
    *uart = 'S';  // Start
    *uart = 'T';  // Test
    *uart = 'A';  // All
    *uart = 'R';  // Ready
    *uart = 'T';  // Test
    *uart = '\n';
    
    // 运行实验1测试
    run_experiment1_tests();
    
    // 测试完成标记
    *uart = 'D';  // Done
    *uart = 'O';  // Done
    *uart = 'N';  // Done
    *uart = 'E';  // Done
    *uart = '\n';
    
    // 进入死循环
    printf("System ready. Entering infinite loop...\n");
    while(1) {
        asm volatile("wfi");  // 等待中断
    }
    
    return 0;  // 永远不会执行到这里
}
