# RISC-V启动代码
.section .text.init
.global _start

_start:
    # 设置栈指针
    la sp, stack_top
    
    # 清零BSS段
    la t0, __bss_start
    la t1, __bss_end
clear_bss:
    beq t0, t1, clear_bss_done
    sd zero, 0(t0)
    addi t0, t0, 8
    j clear_bss
clear_bss_done:
    
    # 跳转到C代码
    call main
    
    # 死循环
halt:
    wfi
    j halt

# BSS段
.section .bss
.align 4
stack_bottom:
    .space 4096
stack_top:
