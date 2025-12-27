// kernel/syscall/sysproc.c - 进程相关系统调用实现
#include "riscv.h"
#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "printf.h"
#include "memory.h"
#include "trap.h"

// 获取当前进程ID
int sys_getpid(void) {
    return myproc()->pid;
}

// 创建子进程
int sys_fork(void) {
    return fork();
}

// 退出当前进程
int sys_exit(void) {
    int n;
    if(argint(0, &n) < 0)
        return -1;
    
    exit(n);
    return 0;  // 不会到达这里
}

// 等待子进程
int sys_wait(void) {
    uint64 p;
    if(argaddr(0, &p) < 0)
        return -1;
    
    return wait((int*)p);
}

// 发送信号给进程
int sys_kill(void) {
    int pid;
    
    if(argint(0, &pid) < 0)
        return -1;
    
    struct proc *p = getproc(pid);
    if(p == 0) {
        return -1;
    }
    
    p->killed = 1;
    if(p->state == SLEEPING) {
        // 如果进程在睡眠，唤醒它
        p->state = RUNNABLE;
    }
    
    return 0;
}

// 调整进程堆大小
int sys_sbrk(void) {
    int addr;
    int n;
    
    if(argint(0, &n) < 0)
        return -1;
    
    struct proc *p = myproc();
    addr = p->size;
    
    if(growproc(n) < 0)
        return -1;
    
    return addr;
}

// 睡眠指定时间
int sys_sleep(void) {
    int n;
    uint ticks0;
    
    if(argint(0, &n) < 0)
        return -1;
    
    acquire(&tickslock);
    ticks0 = ticks;
    while(ticks - ticks0 < (uint)n) {
        if(myproc()->killed) {
            release(&tickslock);
            return -1;
        }
        sleep(&ticks, &tickslock);
    }
    release(&tickslock);
    return 0;
}

// 获取系统运行时间
int sys_uptime(void) {
    uint xticks;
    
    acquire(&tickslock);
    xticks = ticks;
    release(&tickslock);
    return xticks;
}

// 主动让出CPU
int sys_yield(void) {
    yield();
    return 0;
}

// 执行程序（简化实现）
int sys_exec(void) {
    char path[256];
    uint64 argv;
    
    if(argstr(0, path, sizeof(path)) < 0 || argaddr(1, &argv) < 0) {
        return -1;
    }
    
    // 简化实现：只打印要执行的程序名
    printf("exec: %s\n", path);
    return -1;  // 暂时返回失败
}

// 管道系统调用（简化实现）
int sys_pipe(void) {
    uint64 fdarray;
    if(argaddr(0, &fdarray) < 0)
        return -1;
    
    // 简化实现：返回失败
    printf("pipe: not implemented\n");
    return -1;
}

// 设置进程优先级
// 参数：pid（进程ID），priority（优先级，1-10）
// 返回：成功返回0，失败返回-1
int sys_setpriority(void) {
    int pid, priority;
    
    // 获取参数
    if(argint(0, &pid) < 0 || argint(1, &priority) < 0)
        return -1;
    
    // 验证优先级范围
    if(priority < MINPRIORITY || priority > MAXPRIORITY)
        return -1;
    
    // 查找目标进程
    struct proc *p = getproc(pid);
    if(p == 0)
        return -1;
    
    // 设置优先级（同时更新基础优先级和当前优先级）
    acquire(&p->lock);
    p->base_priority = priority;
    p->priority = priority;  // 重置当前优先级为基础优先级
    release(&p->lock);
    
    return 0;
}

// 获取进程优先级
// 参数：pid（进程ID）
// 返回：成功返回优先级，失败返回-1
int sys_getpriority(void) {
    int pid;
    
    // 获取参数
    if(argint(0, &pid) < 0)
        return -1;
    
    // 如果pid为0，返回当前进程的优先级
    if(pid == 0) {
        struct proc *p = myproc();
        if(p == 0)
            return -1;
        return p->priority;
    }
    
    // 查找目标进程
    struct proc *p = getproc(pid);
    if(p == 0)
        return -1;
    
    // 获取优先级
    acquire(&p->lock);
    int priority = p->priority;
    release(&p->lock);
    
    return priority;
}