// kernel/trap/trap.c - 中断和异常处理
#include "riscv.h"
#include "types.h"
#include "param.h"
#include "trap.h"
#include "memory.h"
#include "printf.h"
#include "proc.h"
#include "syscall.h"

// 全局变量
int timer_ticks = 0;
uint ticks = 0;                    // 系统时钟滴答计数
struct spinlock tickslock;         // 保护ticks的锁

// 外部函数声明
extern struct cpu* mycpu(void);

// 中断向量表
#define MAX_INTERRUPTS 16
typedef void (*interrupt_handler_t)(void);

struct interrupt_entry {
    interrupt_handler_t handler;
    int priority;
    int enabled;
    char name[16];
};

static struct interrupt_entry interrupt_table[MAX_INTERRUPTS];

// 中断优先级定义
#define INT_PRIORITY_CRITICAL 0
#define INT_PRIORITY_HIGH     1
#define INT_PRIORITY_NORMAL   2
#define INT_PRIORITY_LOW      3

// 初始化中断向量表
void init_interrupt_table(void) {
    for(int i = 0; i < MAX_INTERRUPTS; i++) {
        interrupt_table[i].handler = 0;
        interrupt_table[i].priority = INT_PRIORITY_LOW;
        interrupt_table[i].enabled = 0;
        interrupt_table[i].name[0] = '\0';
    }
}

// 注册中断处理函数
int register_interrupt(int irq, interrupt_handler_t handler, int priority, const char *name) {
    if(irq < 0 || irq >= MAX_INTERRUPTS) {
        return -1; // 无效的中断号
    }
    
    interrupt_table[irq].handler = handler;
    interrupt_table[irq].priority = priority;
    interrupt_table[irq].enabled = 1;
    
    // 复制名称
    int i = 0;
    while(name[i] && i < 15) {
        interrupt_table[irq].name[i] = name[i];
        i++;
    }
    interrupt_table[irq].name[i] = '\0';
    
    return 0;
}

// 启用中断
void enable_interrupt(int irq) {
    if(irq >= 0 && irq < MAX_INTERRUPTS) {
        interrupt_table[irq].enabled = 1;
    }
}

// 禁用中断
void disable_interrupt(int irq) {
    if(irq >= 0 && irq < MAX_INTERRUPTS) {
        interrupt_table[irq].enabled = 0;
    }
}

// 初始化中断系统
void trap_init(void) {
    volatile char *uart = (volatile char *)UART_BASE;
    *uart = 'I';  // Interrupt init
    
    // 初始化ticks锁
    initlock(&tickslock, "ticks");
    
    // 1. 设置机器模式时钟中断向量
    w_mtvec((uint64)timervec);
    
    // 2. 启用机器模式时钟中断和外部中断
    uint64 mie_val = r_mie();
    w_mie(mie_val | MIE_MTIE | MIE_MEIE);  // MTIE + MEIE
    *uart = 'm';  // Machine interrupt enabled
    
    // 3. 设置机器模式中断委托 - 将时钟中断和外部中断委托给监督模式
    uint64 mideleg_val = r_mideleg();
    w_mideleg(mideleg_val | (1L << 5) | (1L << 9));  // STIP + SEIP
    *uart = 'd';  // Delegation set
    
    // 4. 设置监督模式中断向量
    w_stvec((uint64)kernelvec);
    *uart = 'v';  // Vector set
    
    // 5. 启用监督模式时钟中断和外部中断
    uint64 sie_val = r_sie();
    w_sie(sie_val | SIE_STIE | SIE_SEIE);  // STIE + SEIE
    *uart = 'e';  // Supervisor interrupt enabled
    
    // 6. 启用监督模式中断
    intr_on();
    *uart = 's';  // Supervisor status set
    
    // 7. 初始化时钟
    timer_init();
    *uart = 't';  // Timer init
    
    *uart = 'i';  // Interrupt init done
}

// 中断处理主函数
void trap_handler(struct trapframe *tf) {
    volatile char *uart = (volatile char *)UART_BASE;
    *uart = 'H';  // Handler called
    
    // 读取实际的中断原因
    uint64 scause = r_scause();
    
    // 判断是中断还是异常（最高位为1表示中断）
    int is_interrupt = (scause >> 63) != 0;
    uint64 cause_code = scause & 0x7FFFFFFF;
    
    if(is_interrupt) {
        // 这是中断
        if(cause_code == 5) {
            // 时钟中断 (STIP = 5)
            timer_interrupt();
        } else if(cause_code == 9) {
            // 外部中断 (SEIP = 9) - 可能是UART输入中断
            extern void uartintr(void);
            uartintr();
        } else {
            // 其他中断类型
            *uart = 'I';  // Interrupt
            *uart = '0' + (cause_code & 0xf);
        }
    } else {
        // 这是异常
        if(cause_code == 8) {
            // 系统调用
            *uart = 'S';  // Syscall detected
            handle_syscall(tf);
        } else {
            // 其他异常
            *uart = 'E';  // Exception detected
            handle_exception(tf);
        }
    }
}

// 内核陷阱处理
void kerneltrap(struct trapframe *tf) {
    uint64 sepc = r_sepc();
    uint64 sstatus = r_sstatus();
    
    // 检查是否在S模式
    if((sstatus & SSTATUS_SPP) == 0)
        panic("kerneltrap: not from supervisor mode");
    
    // 使用传入的trapframe
    tf->epc = sepc;
    tf->kernel_satp = r_satp();
    tf->kernel_sp = (uint64)tf + sizeof(*tf);
    tf->kernel_trap = (uint64)kerneltrap;
    
    trap_handler(tf);
    
    // 恢复执行
    w_sepc(sepc);
    w_sstatus(sstatus);
}

// 开启中断
void intr_on(void) {
    w_sstatus(r_sstatus() | SSTATUS_SIE);
}

// 关闭中断
void intr_off(void) {
    w_sstatus(r_sstatus() & ~SSTATUS_SIE);
}


// 获取中断状态
int intr_get(void) {
    uint64 x = r_sstatus();
    return (x & SSTATUS_SIE) != 0;
}

// 时钟中断处理
void timer_interrupt(void) {
    timer_ticks++;
    
    // 更新系统时钟滴答
    acquire(&tickslock);
    ticks++;
    wakeup(&ticks);
    release(&tickslock);
    
    // 更新当前运行进程的CPU时间（使用ticks）
    extern struct cpu* mycpu(void);
    struct cpu *c = mycpu();
    if(c != 0 && c->proc != 0) {
        struct proc *p = c->proc;
        acquire(&p->lock);
        if(p->state == RUNNING && p->start_ticks > 0) {
            // 计算从开始运行到现在的ticks数
            uint64 current_ticks = ticks;
            if(current_ticks > p->start_ticks) {
                uint64 elapsed = current_ticks - p->start_ticks;
                p->cpu_time += elapsed;
                p->start_ticks = current_ticks;  // 更新开始时间
            }
        }
        release(&p->lock);
    }
    
    // 大幅减少输出频率，避免满屏幕输出
    volatile char *uart = (volatile char *)UART_BASE;
    if(timer_ticks % 10000 == 0) {  // 每10000次中断才输出一次
        *uart = 'T';  // Timer interrupt
        *uart = '0' + (timer_ticks / 10000) % 10;  // 显示中断次数
    }
    
    // 更新中断统计（如果测试模块可用）
    extern void update_interrupt_stats(int type);
    update_interrupt_stats(0); // 0 = Timer interrupt
    
    // 设置下次时钟中断 - 使用更合理的间隔
    w_stimecmp(r_time() + 1000000);  // 1,000,000 cycles ≈ 0.01秒
}

// 初始化时钟
void timer_init(void) {
    // 获取当前时间
    uint64 time = r_time();
    
    // 设置第一次时钟中断（使用合理的时间间隔）
    w_stimecmp(time + 1000000);  // 1,000,000 cycles ≈ 0.01秒
}

// 异常处理
void handle_exception(struct trapframe *tf) {
    uint64 scause = r_scause();
    uint64 stval = r_stval();
    uint64 sepc = r_sepc();
    volatile char *uart = (volatile char *)UART_BASE;
    
    // 使用tf参数避免警告
    (void)tf;
    
    // 输出异常信息
    *uart = 'X';  // Exception
    *uart = '0' + (scause & 0xf);  // 异常代码
    
    switch(scause) {
        case 0: // 指令地址未对齐
            *uart = 'A';  // Alignment
            printf("Instruction address misaligned at 0x%lx\n", sepc);
            break;
            
        case 1: // 指令访问故障
            *uart = 'I';  // Instruction fault
            printf("Instruction access fault at 0x%lx\n", sepc);
            break;
            
        case 2: // 非法指令
            *uart = 'L';  // Illegal instruction
            printf("Illegal instruction at 0x%lx\n", sepc);
            break;
            
        case 3: // 断点
            *uart = 'B';  // Breakpoint
            printf("Breakpoint at 0x%lx\n", sepc);
            break;
            
        case 4: // 加载地址未对齐
            printf("Load address misaligned at 0x%lx\n", stval);
            break;
            
        case 5: // 加载访问故障
            *uart = 'F';  // Load fault
            printf("Load access fault at 0x%lx\n", stval);
            break;
            
        case 6: // 存储地址未对齐
            *uart = 'S';  // Store misaligned
            printf("Store address misaligned at 0x%lx\n", stval);
            break;
            
        case 7: // 存储访问故障
            *uart = 'T';  // Store fault
            printf("Store access fault at 0x%lx\n", stval);
            break;
            
        case 8: // 用户模式环境调用
            *uart = 'U';  // User ecall
            printf("User mode ecall at 0x%lx\n", sepc);
            break;
            
        case 9: // 监督模式环境调用
            *uart = 'S';  // Supervisor ecall
            printf("Supervisor mode ecall at 0x%lx\n", sepc);
            break;
            
        case 11: // 机器模式环境调用
            printf("Machine mode ecall at 0x%lx\n", sepc);
            break;
            
        case 12: // 指令页故障
            *uart = 'P';  // Page fault
            printf("Instruction page fault at 0x%lx\n", stval);
            break;
            
        case 13: // 加载页故障
            *uart = 'P';  // Page fault
            printf("Load page fault at 0x%lx\n", stval);
            break;
            
        case 15: // 存储页故障
            *uart = 'P';  // Page fault
            printf("Store page fault at 0x%lx\n", stval);
            break;
            
        default:
            *uart = 'U';  // Unknown
            printf("Unknown exception %lu at 0x%lx\n", scause, sepc);
            break;
    }
    
    // 对于严重错误，panic
    if(scause == 2 || scause == 1) {  // 非法指令或指令访问故障
        panic("Fatal exception");
    }
    
    // 其他异常继续运行
    *uart = 'C';  // Continue
}

// 系统调用处理
void handle_syscall(struct trapframe *tf) {
    // 调用系统调用分发器
    // tf参数暂时未使用，但保留接口一致性
    (void)tf;  // 避免未使用参数警告
    syscall();
}


// panic函数在memory.h中声明，在vm.c中实现

// 中断嵌套控制函数
void push_off(void) {
    int old = intr_get();
    intr_off();
    if(mycpu()->noff == 0)
        mycpu()->intena = old;
    mycpu()->noff += 1;
}

void pop_off(void) {
    struct cpu *c = mycpu();
    if(intr_get())
        panic("pop_off - interruptible");
    if(c->noff < 1)
        panic("pop_off");
    c->noff -= 1;
    if(c->noff == 0 && c->intena)
        intr_on();
}