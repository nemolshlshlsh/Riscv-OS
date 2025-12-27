# kernel/trap/trampoline.S - 中断处理汇编代码

# 内核中断向量入口
.global kernelvec
.align 4
kernelvec:
    # 输出调试信息
    li a0, 0x10000000  # UART_BASE
    li a1, 'V'         # Vector called
    sb a1, 0(a0)
    li a1, 'E'         # Entry
    sb a1, 0(a0)
    
    # 保存完整的上下文到栈上
    addi sp, sp, -256  # 为trapframe分配空间
    
    # 保存通用寄存器
    sd ra, 0(sp)
    sd sp, 8(sp)
    sd gp, 16(sp)
    sd tp, 24(sp)
    sd t0, 32(sp)
    sd t1, 40(sp)
    sd t2, 48(sp)
    sd s0, 56(sp)
    sd s1, 64(sp)
    sd a0, 72(sp)
    sd a1, 80(sp)
    sd a2, 88(sp)
    sd a3, 96(sp)
    sd a4, 104(sp)
    sd a5, 112(sp)
    sd a6, 120(sp)
    sd a7, 128(sp)
    sd s2, 136(sp)
    sd s3, 144(sp)
    sd s4, 152(sp)
    sd s5, 160(sp)
    sd s6, 168(sp)
    sd s7, 176(sp)
    sd s8, 184(sp)
    sd s9, 192(sp)
    sd s10, 200(sp)
    sd s11, 208(sp)
    sd t3, 216(sp)
    sd t4, 224(sp)
    sd t5, 232(sp)
    sd t6, 240(sp)
    
    # 保存CSR寄存器
    csrr a0, sepc
    sd a0, 248(sp)
    csrr a0, sstatus
    sd a0, 256(sp)
    
    # 调用C中断处理函数
    mv a0, sp  # 传递trapframe指针
    call kerneltrap
    
    # 恢复CSR寄存器
    ld a0, 248(sp)
    csrw sepc, a0
    ld a0, 256(sp)
    csrw sstatus, a0
    
    # 恢复通用寄存器
    ld ra, 0(sp)
    ld sp, 8(sp)
    ld gp, 16(sp)
    ld tp, 24(sp)
    ld t0, 32(sp)
    ld t1, 40(sp)
    ld t2, 48(sp)
    ld s0, 56(sp)
    ld s1, 64(sp)
    ld a0, 72(sp)
    ld a1, 80(sp)
    ld a2, 88(sp)
    ld a3, 96(sp)
    ld a4, 104(sp)
    ld a5, 112(sp)
    ld a6, 120(sp)
    ld a7, 128(sp)
    ld s2, 136(sp)
    ld s3, 144(sp)
    ld s4, 152(sp)
    ld s5, 160(sp)
    ld s6, 168(sp)
    ld s7, 176(sp)
    ld s8, 184(sp)
    ld s9, 192(sp)
    ld s10, 200(sp)
    ld s11, 208(sp)
    ld t3, 216(sp)
    ld t4, 224(sp)
    ld t5, 232(sp)
    ld t6, 240(sp)
    
    addi sp, sp, 256  # 恢复栈指针
    
    # 返回
    sret

# 机器模式时钟中断向量
.global timervec
.align 4
timervec:
    # 由于我们已经设置了中断委托，机器模式不应该直接处理时钟中断
    # 这里只做最基本的处理，让中断委托给监督模式
    
    # 直接返回，让中断委托给监督模式处理
    mret