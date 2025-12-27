// kernel/syscall/syscall.c - 系统调用分发机制
#include "riscv.h"
#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "printf.h"
#include "trap.h"
#include "memory.h"

// 系统调用表
struct syscall_desc syscall_table[NSYSCALLS] = {
    [SYS_fork]    {sys_fork,    "fork",    0},
    [SYS_exit]    {sys_exit,    "exit",    1},
    [SYS_wait]    {sys_wait,    "wait",    1},
    [SYS_pipe]    {sys_pipe,    "pipe",    1},
    [SYS_read]    {sys_read,    "read",    3},
    [SYS_write]   {sys_write,   "write",   3},
    [SYS_close]   {sys_close,   "close",   1},
    [SYS_kill]    {sys_kill,    "kill",    1},
    [SYS_exec]    {sys_exec,    "exec",    2},
    [SYS_open]    {sys_open,    "open",    2},
    [SYS_mknod]   {sys_mknod,   "mknod",   3},
    [SYS_unlink]  {sys_unlink,  "unlink",  1},
    [SYS_fstat]   {sys_fstat,   "fstat",   2},
    [SYS_link]    {sys_link,    "link",    2},
    [SYS_mkdir]   {sys_mkdir,   "mkdir",   1},
    [SYS_chdir]   {sys_chdir,   "chdir",   1},
    [SYS_dup]     {sys_dup,     "dup",     1},
    [SYS_getpid]  {sys_getpid,  "getpid",  0},
    [SYS_sbrk]    {sys_sbrk,    "sbrk",    1},
    [SYS_sleep]   {sys_sleep,   "sleep",   1},
    [SYS_uptime]  {sys_uptime,  "uptime",  0},
    [SYS_yield]   {sys_yield,   "yield",   0},
    [SYS_setpriority] {sys_setpriority, "setpriority", 2},
    [SYS_getpriority] {sys_getpriority, "getpriority", 1},
};

// 系统调用调试标志
static int syscall_trace = 0;

// 系统调用分发器
void syscall(void) {
    int num;
    struct proc *p = myproc();
    
    // 从陷阱帧中获取系统调用号
    num = p->trapframe->a7;
    
    // 调试输出
    if(syscall_trace) {
        printf("PID %d: syscall %d (%s)\n", 
               p->pid, num, 
               (num >= 0 && num < NSYSCALLS) ? syscall_table[num].name : "unknown");
    }
    
    // 检查系统调用号有效性
    if(num > 0 && num < NSYSCALLS && syscall_table[num].func) {
        // 调用系统调用实现函数
        p->trapframe->a0 = syscall_table[num].func();
        
        // 调试输出结果
        if(syscall_trace) {
            printf("PID %d: syscall %d returned %d\n", 
                   p->pid, num, p->trapframe->a0);
        }
    } else {
        // 无效的系统调用号
        printf("PID %d: invalid syscall %d\n", p->pid, num);
        p->trapframe->a0 = -1;
    }
}

// 获取整数参数
int argint(int n, int *ip) {
    struct proc *p = myproc();
    
    // 参数在陷阱帧的a0-a5寄存器中
    switch(n) {
        case 0: *ip = p->trapframe->a0; break;
        case 1: *ip = p->trapframe->a1; break;
        case 2: *ip = p->trapframe->a2; break;
        case 3: *ip = p->trapframe->a3; break;
        case 4: *ip = p->trapframe->a4; break;
        case 5: *ip = p->trapframe->a5; break;
        default: return -1;
    }
    return 0;
}

// 获取地址参数
int argaddr(int n, uint64 *ip) {
    struct proc *p = myproc();
    
    switch(n) {
        case 0: *ip = p->trapframe->a0; break;
        case 1: *ip = p->trapframe->a1; break;
        case 2: *ip = p->trapframe->a2; break;
        case 3: *ip = p->trapframe->a3; break;
        case 4: *ip = p->trapframe->a4; break;
        case 5: *ip = p->trapframe->a5; break;
        default: return -1;
    }
    return 0;
}

// 获取字符串参数
int argstr(int n, char *buf, int max) {
    uint64 addr;
    if(argaddr(n, &addr) < 0)
        return -1;
    
    return copyinstr(myproc()->pagetable, buf, addr, max);
}

// 检查用户指针是否有效
int check_user_ptr(pagetable_t pagetable, uint64 ptr, uint64 size) {
    // 检查指针是否在用户地址空间
    if(ptr >= MAXVA || ptr + size > MAXVA)
        return -1;
    
    // 检查内存区域是否有相应权限
    uint64 va0 = PGROUNDDOWN(ptr);
    uint64 pa0 = walkaddr(pagetable, va0);
    if(pa0 == 0)
        return -1;
    
    // 检查页表项权限
    pte_t *pte = walk(pagetable, va0, 0);
    if(pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0)
        return -1;
    
    return 0;
}

// copyout 函数已在 kernel/mm/vm.c 中实现，这里移除重复定义

// copyin 函数已在 kernel/mm/vm.c 中实现，这里移除重复定义

// copyinstr 函数已在 kernel/mm/vm.c 中实现，这里移除重复定义

// 系统调用调试函数
void syscall_debug(int num, int result) {
    if(syscall_trace) {
        printf("Syscall %d returned %d\n", num, result);
    }
}

// 检查系统调用跟踪是否启用
int syscall_trace_enabled(void) {
    return syscall_trace;
}

// 启用/禁用系统调用跟踪
void syscall_trace_set(int enable) {
    syscall_trace = enable;
}
