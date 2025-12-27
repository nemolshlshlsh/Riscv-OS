# user/usys.S - 用户态系统调用桩代码
# 这个文件定义了用户态程序如何调用系统调用

# 系统调用桩代码宏
.macro syscall name, num
.global \name
\name:
    li a7, \num
    ecall
    ret
.endm

# 定义所有系统调用的桩代码
syscall fork, 1
syscall exit, 2
syscall wait, 3
syscall pipe, 4
syscall read, 5
syscall write, 6
syscall close, 7
syscall kill, 8
syscall exec, 9
syscall open, 10
syscall mknod, 11
syscall unlink, 12
syscall fstat, 13
syscall link, 14
syscall mkdir, 15
syscall chdir, 16
syscall dup, 17
syscall getpid, 18
syscall sbrk, 19
syscall sleep, 20
syscall uptime, 21
syscall yield, 22
