// kernel/mm/kalloc.c - 物理内存分配器
#include "riscv.h"
#include "types.h"
#include "param.h"
#include "memory.h"
#include "spinlock.h"

// 空闲页链表节点
struct run {
    struct run *next;
};

// 简化的CPU结构
struct cpu {
    int id;
};

// 空闲页链表头
struct {
    struct spinlock lock;
    struct run *freelist;
    uint64 total_pages;    // 总页数
    uint64 free_pages;     // 空闲页数
    uint64 allocated_pages; // 已分配页数
} kmem;

// 函数声明
void kfree(void *pa);
extern struct cpu* mycpu(void);

// 初始化内存分配器
void kinit(void) {
    // 初始化锁
    // 注意：这里简化了锁的实现，实际应该实现spinlock
    kmem.freelist = 0;
    kmem.total_pages = 0;
    kmem.free_pages = 0;
    kmem.allocated_pages = 0;
    
    // 将可用内存区域添加到空闲链表
    // 从内核结束位置开始到PHYSTOP
    extern char end[];
    char *p = (char*)PGROUNDUP((uint64)end);
    
    for(; p + PGSIZE <= (char*)PHYSTOP; p += PGSIZE) {
        kfree(p);
    }
    
    // 计算总页数
    kmem.total_pages = kmem.free_pages;
}

// 释放一个页面
void kfree(void *pa) {
    struct run *r;
    
    // 检查地址有效性
    if(((uint64)pa % PGSIZE) != 0 || (char*)pa < (char*)KERNBASE || (uint64)pa >= PHYSTOP)
        return;
    
    // 清零页面内容
    memset(pa, 1, PGSIZE);
    
    // 添加到空闲链表
    r = (struct run*)pa;
    r->next = kmem.freelist;
    kmem.freelist = r;
    
    // 更新统计信息
    kmem.free_pages++;
    if(kmem.allocated_pages > 0) {
        kmem.allocated_pages--;
    }
}

// 分配一个页面
void* kalloc(void) {
    struct run *r;
    
    // 从空闲链表取一个页面
    r = kmem.freelist;
    if(r) {
        kmem.freelist = r->next;
        // 更新统计信息
        kmem.free_pages--;
        kmem.allocated_pages++;
    }
    
    if(r) {
        memset((char*)r, 5, PGSIZE); // 填充垃圾数据用于调试
    }
    
    return (void*)r;
}


// 初始化自旋锁
void initlock(struct spinlock *lk, char *name) {
    lk->locked = 0;
    lk->name = name;
    lk->cpu = 0;
}

// 获取自旋锁
void acquire(struct spinlock *lk) {
    // 使用原子操作实现自旋锁
    while(__sync_lock_test_and_set(&lk->locked, 1) != 0) {
        // 简单的忙等待，不使用pause指令
        volatile int i;
        for(i = 0; i < 100; i++);
    }
    lk->cpu = 0; // 简化，实际应该获取当前CPU ID
}

// 释放自旋锁
void release(struct spinlock *lk) {
    if(lk->locked == 0)
        panic("release: not locked");
    lk->cpu = 0;
    __sync_lock_release(&lk->locked);
}

// 获取内存统计信息
void get_memory_stats(uint64 *total, uint64 *free, uint64 *allocated) {
    acquire(&kmem.lock);
    *total = kmem.total_pages;
    *free = kmem.free_pages;
    *allocated = kmem.allocated_pages;
    release(&kmem.lock);
}

// 检查内存泄漏
int check_memory_leak(void) {
    uint64 total, free, allocated;
    get_memory_stats(&total, &free, &allocated);
    
    // 如果已分配页面数不为0，可能存在内存泄漏
    return allocated != 0;
}

// 检查是否持有锁
int holding(struct spinlock *lk) {
    int r;
    r = (lk->locked && lk->cpu == mycpu());
    return r;
}

