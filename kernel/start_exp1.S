# kernel/start_exp1.S - 实验1专用启动代码
.section .text
.global _start

_start:
    # 调试输出：启动标记
    li t0, 0x10000000    # UART基地址
    li t1, 'S'           # Start标记
    sb t1, 0(t0)         # 输出字符S表示启动
    
    # 设置栈指针
    la sp, stack_top     # 设置栈指针到栈顶
    li t1, 'P'           # Stack Pointer设置完成标记
    sb t1, 0(t0)         # 输出字符P
    
    # 清零BSS段
    la t1, __bss_start   # BSS段起始地址
    la t2, __bss_end     # BSS段结束地址
    li t3, 0             # 清零值
    
bss_clear_loop:
    beq t1, t2, bss_clear_done  # 如果到达BSS段结束，跳转
    sw t3, 0(t1)         # 清零4字节
    addi t1, t1, 4       # 移动到下一个4字节
    j bss_clear_loop     # 继续循环

bss_clear_done:
    li t1, 'B'           # BSS清零完成标记
    sb t1, 0(t0)         # 输出字符B
    
    # 跳转到C主函数
    li t1, 'C'           # C函数调用标记
    sb t1, 0(t0)         # 输出字符C
    call main            # 调用C主函数
    
    # 如果main函数返回（不应该发生），进入死循环
halt:
    li t1, 'H'           # Halt标记
    sb t1, 0(t0)         # 输出字符H
    j halt               # 死循环

# 栈空间定义
.section .bss
.align 16
stack_bottom:
    .space 4096          # 4KB栈空间
stack_top:
