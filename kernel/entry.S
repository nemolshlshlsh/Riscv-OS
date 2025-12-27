# kernel/entry.S - 简化测试版本
.section .text
.global _start

_start:
    # 调试输出：启动标记
    li t0, 0x10000000    # UART基地址
    li t1, 'S'           # 启动标记
    sb t1, 0(t0)         # 输出字符S表示启动
    
    # 先不设置栈，直接跳转测试
    # la sp, stack_top     # 注释掉这行
    # li t1, 'P'           # 注释掉这行
    # sb t1, 0(t0)         # 注释掉这行
    
    # 直接跳转到C主函数
    li t1, 'C'           # C函数调用标记
    sb t1, 0(t0)         # 输出字符C
    call main            # 调用C主函数
    
halt:
    j halt