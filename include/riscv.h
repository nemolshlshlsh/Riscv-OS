#ifndef RISCV_H
#define RISCV_H

#include "types.h"

// RISC-V CSR寄存器
#define CSR_MSTATUS    0x300
#define CSR_MIE        0x304
#define CSR_MTVEC      0x305
#define CSR_MEPC       0x341
#define CSR_MCAUSE     0x342
#define CSR_MTVAL      0x343

// Supervisor模式CSR寄存器
#define CSR_SSTATUS    0x100
#define CSR_SIE        0x104
#define CSR_STVEC      0x105
#define CSR_SEPC       0x141
#define CSR_SCAUSE     0x142
#define CSR_STVAL      0x143
#define CSR_SATP       0x180

// Machine模式CSR寄存器
#define CSR_MEDELEG    0x302
#define CSR_MIDELEG    0x303
#define CSR_MTIMECMP   0x321
#define CSR_MTIME      0xC01

// 内存映射
#define UART_BASE      0x10000000
#define UART_THR       (UART_BASE + 0x00)
#define UART_LSR       (UART_BASE + 0x05)

// 页表相关定义
#define PGSIZE         4096
#define PGSHIFT        12
#define PGMASK         (PGSIZE - 1)

// 虚拟地址空间定义 (Sv39)
#define MAXVA          (1L << (9 + 9 + 9 + 12 - 1))
#define KERNBASE       0x80000000L
#define PHYSTOP        (KERNBASE + 128*1024*1024)

// 页表项格式
#define PTE_V          (1L << 0)  // Valid
#define PTE_R          (1L << 1)  // Read
#define PTE_W          (1L << 2)  // Write
#define PTE_X          (1L << 3)  // Execute
#define PTE_U          (1L << 4)  // User
#define PTE_G          (1L << 5)  // Global
#define PTE_A          (1L << 6)  // Accessed
#define PTE_D          (1L << 7)  // Dirty

// 页表项操作宏
#define PTE2PA(pte)    (((pte) >> 10) << 12)
#define PA2PTE(pa)     ((((uint64)(pa)) >> 12) << 10)
#define PTE_FLAGS(pte) ((pte) & 0x3FF)

// 页表索引提取 - RISC-V Sv39 三级页表
// Level 2: [38:30], Level 1: [29:21], Level 0: [20:12]
#define PX(level, va)  ((((uint64)(va)) >> (30 - 9 * (level))) & 0x1FF)

// 地址对齐宏
#define PGROUNDUP(sz)  (((sz)+PGSIZE-1) & ~(PGSIZE-1))
#define PGROUNDDOWN(a) (((a)) & ~(PGSIZE-1))

// SATP寄存器格式
#define SATP_MODE      0x8000000000000000L
#define SATP_ASID      0x0000000000000FFFL
#define SATP_PPN       0x00000FFFFFFFFFFFL
#define MAKE_SATP(pagetable) (SATP_MODE | (uint64)(pagetable))

// 中断相关定义
#define SSTATUS_SIE     (1L << 1)   // Supervisor Interrupt Enable
#define SSTATUS_SPIE    (1L << 5)   // Supervisor Previous Interrupt Enable
#define SSTATUS_SPP     (1L << 8)   // Supervisor Previous Privilege

// 中断使能位
#define SIE_SSIE        (1L << 1)   // Software Interrupt
#define SIE_STIE        (1L << 5)   // Timer Interrupt
#define SIE_SEIE        (1L << 9)   // External Interrupt

// 机器模式中断使能位
#define MIE_MSIE        (1L << 3)   // Machine Software Interrupt
#define MIE_MTIE        (1L << 7)   // Machine Timer Interrupt
#define MIE_MEIE        (1L << 11)  // Machine External Interrupt

// 机器模式状态寄存器位
#define MSTATUS_MIE     (1L << 3)   // Machine Interrupt Enable

// CLINT地址定义
#define CLINT_BASE      0x02000000L
#define CLINT_MTIME     (CLINT_BASE + 0xBFF8)
#define CLINT_MTIMECMP  (CLINT_BASE + 0x4000)

// 时间相关函数
static inline uint64 r_time() {
    // 使用内存映射方式读取时间
    volatile uint64 *mtime = (volatile uint64 *)CLINT_MTIME;
    return *mtime;
}

static inline void w_stimecmp(uint64 x) {
    // 使用内存映射方式设置时钟比较寄存器
    volatile uint64 *timecmp = (volatile uint64 *)CLINT_MTIMECMP;
    *timecmp = x;
}

// 机器模式时间比较寄存器访问
static inline void w_mtimecmp(uint64 x) {
    // 使用内存映射方式设置机器模式时钟比较寄存器
    volatile uint64 *timecmp = (volatile uint64 *)CLINT_MTIMECMP;
    *timecmp = x;
}

// 中断原因
#define SCAUSE_SSIP     (1L << 1)   // Supervisor Software Interrupt Pending
#define SCAUSE_STIP     (1L << 5)   // Supervisor Timer Interrupt Pending
#define SCAUSE_SEIP     (1L << 9)   // Supervisor External Interrupt Pending

// 异常原因
#define SCAUSE_ECALL_S  8           // Environment call from S-mode
#define SCAUSE_ECALL_M  11          // Environment call from M-mode

// 内联汇编宏
#define wfi()          asm volatile("wfi")
#define mret()         asm volatile("mret")
#define sret()         asm volatile("sret")
#define sfence_vma()   asm volatile("sfence.vma zero, zero")

// CSR读写宏
static inline uint64 r_satp() {
    uint64 x;
    asm volatile("csrr %0, satp" : "=r" (x));
    return x;
}

static inline void w_satp(uint64 x) {
    asm volatile("csrw satp, %0" : : "r" (x));
}

static inline uint64 r_mstatus() {
    uint64 x;
    asm volatile("csrr %0, mstatus" : "=r" (x));
    return x;
}

static inline void w_mstatus(uint64 x) {
    asm volatile("csrw mstatus, %0" : : "r" (x));
}

// Supervisor模式CSR读写
static inline uint64 r_sstatus() {
    uint64 x;
    asm volatile("csrr %0, sstatus" : "=r" (x));
    return x;
}

static inline void w_sstatus(uint64 x) {
    asm volatile("csrw sstatus, %0" : : "r" (x));
}

static inline uint64 r_sie() {
    uint64 x;
    asm volatile("csrr %0, sie" : "=r" (x));
    return x;
}

static inline void w_sie(uint64 x) {
    asm volatile("csrw sie, %0" : : "r" (x));
}

static inline uint64 r_stvec() {
    uint64 x;
    asm volatile("csrr %0, stvec" : "=r" (x));
    return x;
}

static inline void w_stvec(uint64 x) {
    asm volatile("csrw stvec, %0" : : "r" (x));
}

static inline uint64 r_scause() {
    uint64 x;
    asm volatile("csrr %0, scause" : "=r" (x));
    return x;
}

static inline uint64 r_sepc() {
    uint64 x;
    asm volatile("csrr %0, sepc" : "=r" (x));
    return x;
}

static inline void w_sepc(uint64 x) {
    asm volatile("csrw sepc, %0" : : "r" (x));
}

static inline uint64 r_stval() {
    uint64 x;
    asm volatile("csrr %0, stval" : "=r" (x));
    return x;
}

// Machine模式CSR读写
static inline uint64 r_mideleg() {
    uint64 x;
    asm volatile("csrr %0, mideleg" : "=r" (x));
    return x;
}

static inline void w_mideleg(uint64 x) {
    asm volatile("csrw mideleg, %0" : : "r" (x));
}

static inline uint64 r_medeleg() {
    uint64 x;
    asm volatile("csrr %0, medeleg" : "=r" (x));
    return x;
}

static inline void w_medeleg(uint64 x) {
    asm volatile("csrw medeleg, %0" : : "r" (x));
}

// 机器模式CSR访问函数
static inline uint64 r_mie() {
    uint64 x;
    asm volatile("csrr %0, mie" : "=r" (x));
    return x;
}

static inline void w_mie(uint64 x) {
    asm volatile("csrw mie, %0" : : "r" (x));
}

static inline uint64 r_mtvec() {
    uint64 x;
    asm volatile("csrr %0, mtvec" : "=r" (x));
    return x;
}

static inline void w_mtvec(uint64 x) {
    asm volatile("csrw mtvec, %0" : : "r" (x));
}

static inline uint64 r_mcause() {
    uint64 x;
    asm volatile("csrr %0, mcause" : "=r" (x));
    return x;
}

static inline uint64 r_mepc() {
    uint64 x;
    asm volatile("csrr %0, mepc" : "=r" (x));
    return x;
}

static inline void w_mepc(uint64 x) {
    asm volatile("csrw mepc, %0" : : "r" (x));
}

// CPU数量在param.h中定义

// 线程指针相关函数
static inline uint64 r_tp() {
    uint64 x;
    asm volatile("mv %0, tp" : "=r" (x) );
    return x;
}

static inline void w_tp(uint64 x) {
    asm volatile("mv tp, %0" : : "r" (x));
}

// 机器模式CSR访问函数
static inline uint64 r_cycle() {
    uint64 x;
    asm volatile("csrr %0, cycle" : "=r" (x));
    return x;
}

static inline uint64 r_instret() {
    uint64 x;
    asm volatile("csrr %0, instret" : "=r" (x));
    return x;
}

// 声明外部函数（在其他头文件中定义）
extern void panic(char*);
extern void intr_on(void);
extern void intr_off(void);
extern int intr_get(void);

#endif
