// kernel/proc/proc.c - 进程管理实现
#include "riscv.h"
#include "types.h"
#include "param.h"
#include "proc.h"
#include "memory.h"
#include "trap.h"
#include "printf.h"

// 函数声明
int allocpid(void);
void forkret(void);
void usertrapret(void);
void freepagetable(pagetable_t pagetable, uint64 sz);
int uvmcopy(pagetable_t old, pagetable_t new, uint64 sz);
int safestrcpy(char *s, char *t, int n);
void push_off(void);
void pop_off(void);

// 全局变量
struct proc proc[NPROC];           // 进程表
struct cpu cpus[NCPU];             // CPU表
struct proc *initproc;             // 初始进程
int nextpid = 1;                   // 下一个进程ID
struct spinlock pidlock;           // PID分配锁

// 初始化进程系统
void procinit(void) {
    struct proc *p;
    
    printf("Initializing process system...\n");
    
    // 初始化进程表
    for(p = proc; p < &proc[NPROC]; p++) {
        initlock(&p->lock, "proc");
        p->state = UNUSED;
        p->kstack = 0;
        p->pid = 0;
        p->parent = 0;
        p->pagetable = 0;
        p->trapframe = 0;
        p->context.ra = 0;
        p->context.sp = 0;
        p->killed = 0;
        p->xstate = 0;
        p->chan = 0;
        p->created_time = 0;
        p->cpu_time = 0;
        p->start_ticks = 0;
        p->timeslice_used = 0;
        p->last_boost_time = 0;
        p->priority = DEFAULT_PRIORITY;
        p->base_priority = DEFAULT_PRIORITY;
        memset(p->name, 0, sizeof(p->name));
    }
    
    // 初始化PID锁
    initlock(&pidlock, "nextpid");
    
    // 初始化CPU
    for(int i = 0; i < NCPU; i++) {
        cpus[i].proc = 0;
        cpus[i].noff = 0;
        cpus[i].intena = 0;
    }
    
    printf("Process system initialized with %d processes\n", NPROC);
}

// 分配进程结构
struct proc* allocproc(void) {
    struct proc *p;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        acquire(&p->lock);
        if(p->state == UNUSED) {
            goto found;
        } else {
            release(&p->lock);
        }
    }
    return 0;

found:
    p->pid = allocpid();
    p->state = USED;
    
    // 分配内核栈
    if((p->kstack = (uint64)kalloc()) == 0) {
        freeproc(p);
        release(&p->lock);
        return 0;
    }
    
    // 设置内核栈指针
    p->context.sp = p->kstack + PGSIZE;
    p->context.ra = (uint64)forkret;
    
    // 分配陷阱帧
    if((p->trapframe = (struct trapframe *)kalloc()) == 0) {
        freeproc(p);
        release(&p->lock);
        return 0;
    }
    
    // 初始化陷阱帧
    p->trapframe->kernel_sp = p->kstack + PGSIZE;
    p->trapframe->kernel_trap = 1;
    
    // 设置创建时间
    p->created_time = r_time();
    p->cpu_time = 0;
    p->start_ticks = 0;
    
    release(&p->lock);
    return p;
}

// 分配进程ID
int allocpid(void) {
    int pid;
    
    acquire(&pidlock);
    pid = nextpid;
    nextpid = nextpid + 1;
    release(&pidlock);
    
    return pid;
}

// 释放进程资源
void freeproc(struct proc *p) {
    if(p->trapframe)
        kfree((void*)p->trapframe);
    p->trapframe = 0;
    
    if(p->kstack)
        kfree((void*)p->kstack);
    p->kstack = 0;
    
    if(p->pagetable)
        freepagetable(p->pagetable, 0);
    p->pagetable = 0;
    
    p->pid = 0; // 清除进程ID
    p->parent = 0; // 清除父进程指针
    p->name[0] = 0; // 清除进程名称
    p->chan = 0;// 清除等待通道
    p->killed = 0; // 清除杀死标志
    p->xstate = 0;// 清除退出状态
    p->state = UNUSED;// 清除进程状态
}

// 创建子进程
int fork(void) {
    struct proc *np;
    struct proc *p = myproc();
    
    // 分配新进程
    if((np = allocproc()) == 0) {
        return -1;// 分配失败
    }
    
    // 复制用户内存
    if(uvmcopy(p->pagetable, np->pagetable, p->size) < 0) {
        freeproc(np);
        release(&np->lock);
        return -1;// 复制失败
    }
    np->size = p->size;// 复制进程大小
    
    // 复制陷阱帧
    *(np->trapframe) = *(p->trapframe);
    
    // 设置返回值
    np->trapframe->a0 = 0;  // 子进程返回0// 清除陷阱帧返回值
    p->trapframe->a0 = np->pid;  // 父进程返回子进程PID// 设置陷阱帧返回值
    
    // 设置父子关系
    np->parent = p;// 设置父子关系
    
    // 复制进程名称
    safestrcpy(np->name, p->name, sizeof(p->name));// 复制进程名称
    
    // 标记为可运行
    acquire(&np->lock);
    np->state = RUNNABLE;// 设置进程状态
    release(&np->lock);
    
    return np->pid;// 返回子进程PID 成功
}

// 退出当前进程
void exit(int status) {
    struct proc *p = myproc();
    
    if(p == initproc)
        panic("init exiting");// 初始进程退出
    
    // 关闭所有打开的文件
    // 这里简化处理，实际应该关闭文件描述符
    
    // 获取父进程
    acquire(&p->parent->lock);
    
    // 将子进程交给init进程
    for(struct proc *pp = proc; pp < &proc[NPROC]; pp++) {
        if(pp->parent == p) {
            pp->parent = initproc;// 设置父进程为初始进程
            if(pp->state == ZOMBIE)
                wakeup(initproc);// 唤醒初始进程
        }
    }
    
    // 唤醒父进程
    p->xstate = status;// 设置退出状态
    p->state = ZOMBIE;// 设置进程状态
    wakeup(p->parent);// 唤醒父进程
    
    release(&p->parent->lock);
    
    // 调度到其他进程
    sched();// 调度到其他进程
    panic("zombie exit");
}

// 等待子进程
int wait(int *status) {
    struct proc *p = myproc();
    struct proc *pp;
    int havekids, pid;
    
    acquire(&p->lock);
    
    for(;;) {
        // 扫描子进程
        havekids = 0;
        for(pp = proc; pp < &proc[NPROC]; pp++) {
            if(pp->parent == p) {
                acquire(&pp->lock);
                
                if(pp->state == ZOMBIE) {
                    // 找到僵尸子进程
                    pid = pp->pid;
                    if(status != 0 && copyout(p->pagetable, (uint64)status, (char *)&pp->xstate, sizeof(pp->xstate)) < 0) {
                        release(&pp->lock);
                        release(&p->lock);
                        return -1;// 复制失败
                    }
                    freeproc(pp);
                    release(&pp->lock);
                    release(&p->lock);
                    return pid;// 返回子进程PID
                }
                release(&pp->lock);
                havekids = 1;
            }
        }
        
        // 没有子进程
        if(!havekids || p->killed) {
            release(&p->lock);
            return -1;// 没有子进程
        }
        
        // 等待子进程退出
        sleep(p, &p->lock);// 等待子进程退出    
    }
}

// 主动让出CPU
void yield(void) {
    struct proc *p = myproc();
    acquire(&p->lock);
    p->state = RUNNABLE;
    // 主动让出CPU时，重置时间片，保持当前优先级
    // 这样可以鼓励协作式多任务，避免优先级被降低
    p->timeslice_used = 0;
    sched();
    release(&p->lock);
}

// 调度器（支持优先级调度和CPU时间统计）
void scheduler(void) {
    struct proc *p;
    struct proc *selected = 0;
    struct cpu *c = mycpu();
    
    c->proc = 0;
    
    for(;;) {
        // 检查Ctrl+C中断
        extern volatile int uart_ctrlc_received;
        if(uart_ctrlc_received) {
            printf("\nReceived Ctrl+C. Shutting down gracefully...\n");
            
            
            // 进入永久等待，实际系统可以通过shutdown或重启
            printf("System halted. Press Ctrl+C in host terminal to exit QEMU.\n");
            for(;;) {
                asm volatile("wfi");  // 等待中断
            }
        }
        
        // 开启中断
        intr_on();
        
        // 获取当前时间（用于优先级衰减和提升）
        extern uint ticks;
        extern struct spinlock tickslock;
        uint64 current_ticks;
        acquire(&tickslock);
        current_ticks = ticks;
        release(&tickslock);
        
        // 优先级提升机制：对于长时间等待的进程，提升其优先级
        // 这确保了低优先级进程不会永远等待（防止饥饿）
        for(p = proc; p < &proc[NPROC]; p++) {
            acquire(&p->lock);
            if(p->state == RUNNABLE) {
                // 如果进程长时间等待（超过PRIORITY_BOOST_INTERVAL），提升优先级
                if(p->last_boost_time > 0 && 
                   current_ticks - p->last_boost_time > PRIORITY_BOOST_INTERVAL) {
                    // 提升优先级，但不超过基础优先级
                    if(p->priority < p->base_priority) {
                        p->priority++;
                    }
                    p->last_boost_time = current_ticks;
                } else if(p->last_boost_time == 0) {
                    // 首次运行，记录时间
                    p->last_boost_time = current_ticks;
                }
            }
            release(&p->lock);
        }
        
        // 优先级调度：选择优先级最高的可运行进程
        selected = 0;
        int highest_priority = 0;
        
        // 第一遍：找到最高优先级
        for(p = proc; p < &proc[NPROC]; p++) {
            acquire(&p->lock);
            if(p->state == RUNNABLE) {
                // 优先级越高（数值越大）越优先
                if(p->priority > highest_priority) {
                    highest_priority = p->priority;
                }
            }
            release(&p->lock);
        }
        
        // 第二遍：选择最高优先级的进程
        // 如果有相同优先级，选择等待时间最长的（FIFO，确保公平性）
        uint64 oldest_wait_time = 0;
        for(p = proc; p < &proc[NPROC]; p++) {
            acquire(&p->lock);
            if(p->state == RUNNABLE && p->priority == highest_priority) {
                // 选择等待时间最长的进程（最公平）
                uint64 wait_time = (p->last_boost_time > 0) ? 
                                   (current_ticks - p->last_boost_time) : UINT64_MAX;
                if(selected == 0 || wait_time > oldest_wait_time) {
                    if(selected != 0)
                        release(&selected->lock);
                    selected = p;
                    oldest_wait_time = wait_time;
                    // 不释放锁，因为后面还要使用
                } else {
                    release(&p->lock);
                }
            } else {
                release(&p->lock);
            }
        }
        
        // 如果没找到，回退到轮询调度
        if(selected == 0) {
            for(p = proc; p < &proc[NPROC]; p++) {
                acquire(&p->lock);
                if(p->state == RUNNABLE) {
                    selected = p;
                    break;
                }
                release(&p->lock);
            }
        }
        
        // 如果找到可运行进程
        if(selected != 0) {
            p = selected;
            
            // 获取当前ticks（需要访问trap.c中的ticks）
            extern uint ticks;
            extern struct spinlock tickslock;
            uint64 start_ticks_val;
            acquire(&tickslock);
            start_ticks_val = ticks;
            release(&tickslock);
            
            // 如果进程之前运行过，更新CPU时间
            if(p->start_ticks > 0) {
                uint64 elapsed = start_ticks_val - p->start_ticks;
                p->cpu_time += elapsed;
            }
            
            // 记录开始运行的ticks
            p->start_ticks = start_ticks_val;
            // 更新最后提升时间（进程开始运行，重置等待时间）
            p->last_boost_time = start_ticks_val;
            
            // 切换到选中的进程
            p->state = RUNNING;
            c->proc = p;
            swtch(&c->context, &p->context);
            
            // 进程返回（时间片用完或主动让出）
            // 更新CPU时间 - 使用当前ticks
            acquire(&tickslock);
            uint64 end_ticks_val = ticks;
            release(&tickslock);
            
            // 计算运行时间并更新CPU时间
            if(p->start_ticks > 0 && end_ticks_val >= p->start_ticks) {
                uint64 elapsed = end_ticks_val - p->start_ticks;
                p->cpu_time += elapsed;
                p->timeslice_used += elapsed;
                
                // 时间片用完后，降低优先级（防止高优先级进程独占CPU）
                // 但优先级不会低于基础优先级的一半
                if(p->timeslice_used >= TIMESLICE) {
                    if(p->priority > p->base_priority / 2) {
                        p->priority--;
                    }
                    p->timeslice_used = 0;  // 重置时间片
                }
            } else if(p->start_ticks == 0) {
                // 如果start_ticks为0，说明进程刚被调度，至少记录1个tick
                p->cpu_time += 1;
                p->timeslice_used += 1;
            }
            
            p->start_ticks = 0;  // 重置
            
            // 如果进程主动让出CPU（yield），重置时间片，保持优先级
            // 如果时间片用完，优先级已经在上面降低了
            
            c->proc = 0;
            release(&p->lock);
        } else {
            // 没有可运行进程，等待中断
            asm volatile("wfi");
        }
    }
}

// 调度切换
void sched(void) {
    int intena;
    struct proc *p = myproc();
    
    if(!holding(&p->lock))
        panic("sched p->lock");
    if(mycpu()->noff != 1)
        panic("sched locks");
    if(p->state == RUNNING)
        panic("sched running");
    if(intr_get())
        panic("sched interruptible");
    
    intena = mycpu()->intena;
    swtch(&p->context, &mycpu()->context);
    mycpu()->intena = intena;
}

// 唤醒等待进程
void wakeup(void *chan) {
    struct proc *p;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        if(p != myproc()) {
            acquire(&p->lock);
            if(p->state == SLEEPING && p->chan == chan) {
                p->state = RUNNABLE;
            }
            release(&p->lock);
        }
    }
}

// 睡眠等待
void sleep(void *chan, struct spinlock *lk) {
    struct proc *p = myproc();
    
    // 如果没有进程上下文（初始化阶段），直接返回
    // 在初始化阶段，我们假设是单线程的，不需要睡眠
    if(p == 0) {
        // 在初始化阶段，简单自旋等待（实际上不应该发生，因为初始化是单线程的）
        return;
    }
    
    // 必须持有锁
    if(lk != &p->lock) {
        acquire(&p->lock);
        release(lk);
    }
    
    // 进入睡眠
    p->chan = chan;
    p->state = SLEEPING;
    
    sched();
    
    // 被唤醒后清理
    p->chan = 0;
    
    // 重新获取锁
    if(lk != &p->lock) {
        release(&p->lock);
        acquire(lk);
    }
}

// 增长进程内存
int growproc(int n) {
    uint64 sz;
    struct proc *p = myproc();
    
    sz = p->size;
    if(n > 0) {
        // 简化实现：只增加size字段，不实际分配内存
        p->size += n;
    } else if(n < 0) {
        // 减少内存 - 检查是否会下溢
        if((int64_t)sz + n < 0)
            return -1;
        p->size += n;
    }
    return 0;
}

// 获取当前进程
struct proc* myproc(void) {
    push_off();
    struct cpu *c = mycpu();
    struct proc *p = c->proc;
    pop_off();
    return p;
}

// 获取当前CPU
struct cpu* mycpu(void) {
    int id = r_tp();
    struct cpu *c = &cpus[id];
    return c;
}

// 根据PID获取进程
struct proc* getproc(int pid) {
    struct proc *p;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        if(p->pid == pid) {
            return p;
        }
    }
    return 0;
}

// 显示进程统计信息
void procstats(void) {
    struct proc *p;
    int count = 0;
    
    printf("=== Process Statistics ===\n");
    printf("PID\tState\t\tPriority\tName\n");
    printf("---\t-----\t\t--------\t----\n");
    
    for(p = proc; p < &proc[NPROC]; p++) {
        if(p->state != UNUSED) {
            printf("%d\t", p->pid);
            switch(p->state) {
                case USED: printf("USED\t\t"); break;
                case SLEEPING: printf("SLEEPING\t"); break;
                case RUNNABLE: printf("RUNNABLE\t"); break;
                case RUNNING: printf("RUNNING\t\t"); break;
                case ZOMBIE: printf("ZOMBIE\t\t"); break;
                default: printf("UNKNOWN\t\t"); break;
            }
            printf("%d\t\t%s\n", p->priority, p->name);
            count++;
        }
    }
    printf("Total processes: %d\n", count);
}

// 获取进程数量
int getproccount(void) {
    struct proc *p;
    int count = 0;
    
    for(p = proc; p < &proc[NPROC]; p++) {
        if(p->state != UNUSED) {
            count++;
        }
    }
    return count;
}

// fork返回函数
void forkret(void) {
    static int first = 1;
    
    // 仍然持有p->lock
    release(&myproc()->lock);
    
    if(first) {
        first = 0;
        // 文件系统初始化
        // 这里简化处理
    }
    
    usertrapret();
}

// 用户陷阱返回
void usertrapret(void) {
    // 关闭中断
    intr_off();
    
    // 发送信号给用户空间
    // 这里简化处理
}

// 锁相关函数在kalloc.c中实现
