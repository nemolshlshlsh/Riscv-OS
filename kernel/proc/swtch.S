# kernel/proc/swtch.S - 上下文切换汇编代码

# 上下文切换函数
# void swtch(struct context *old, struct context *new);
# 保存当前上下文到old，从new恢复上下文

.globl swtch
swtch:
        # 保存当前上下文到old
        sd ra, 0(a0)      # 保存返回地址
        sd sp, 8(a0)      # 保存栈指针
        sd s0, 16(a0)     # 保存寄存器s0
        sd s1, 24(a0)     # 保存寄存器s1
        sd s2, 32(a0)     # 保存寄存器s2
        sd s3, 40(a0)     # 保存寄存器s3
        sd s4, 48(a0)     # 保存寄存器s4
        sd s5, 56(a0)     # 保存寄存器s5
        sd s6, 64(a0)     # 保存寄存器s6
        sd s7, 72(a0)     # 保存寄存器s7
        sd s8, 80(a0)     # 保存寄存器s8
        sd s9, 88(a0)     # 保存寄存器s9
        sd s10, 96(a0)    # 保存寄存器s10
        sd s11, 104(a0)   # 保存寄存器s11

        # 从new恢复上下文
        ld ra, 0(a1)      # 恢复返回地址
        ld sp, 8(a1)      # 恢复栈指针
        ld s0, 16(a1)     # 恢复寄存器s0
        ld s1, 24(a1)     # 恢复寄存器s1
        ld s2, 32(a1)     # 恢复寄存器s2
        ld s3, 40(a1)     # 恢复寄存器s3
        ld s4, 48(a1)     # 恢复寄存器s4
        ld s5, 56(a1)     # 恢复寄存器s5
        ld s6, 64(a1)     # 恢复寄存器s6
        ld s7, 72(a1)     # 恢复寄存器s7
        ld s8, 80(a1)     # 恢复寄存器s8
        ld s9, 88(a1)     # 恢复寄存器s9
        ld s10, 96(a1)    # 恢复寄存器s10
        ld s11, 104(a1)   # 恢复寄存器s11

        ret               # 返回到新上下文的返回地址
