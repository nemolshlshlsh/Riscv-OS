// kernel/mm/vm.c - 虚拟内存管理
#include "riscv.h"
#include "types.h"
#include "param.h"
#include "memory.h"

// 内核页表
pagetable_t kernel_pagetable;

// 外部符号，由链接器定义
extern char etext[];  // 内核代码结束位置

// 函数声明
void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int do_free);

// 创建内核页表
pagetable_t kvmmake(void) {
    pagetable_t kpgtbl;
    volatile char *uart = (volatile char *)UART_BASE;
    
    kpgtbl = (pagetable_t)kalloc();
    if(kpgtbl == 0)
        return 0;
    memset(kpgtbl, 0, PGSIZE);
    
    *uart = '1';  // 开始映射
    
    // 只映射一小块内核区域进行测试
    kvmmap(kpgtbl, KERNBASE, KERNBASE, 0x10000, PTE_R | PTE_W | PTE_X);
    *uart = '2';  // 内核映射完成
    
    return kpgtbl;
}

// 添加映射到内核页表
void kvmmap(pagetable_t kpgtbl, uint64 va, uint64 pa, uint64 sz, int perm) {
    if(mappages(kpgtbl, va, sz, pa, perm) != 0)
        panic("kvmmap");
}

// 初始化内核页表
void kvminit(void) {
    kernel_pagetable = kvmmake();
}

// 启用分页
void kvminithart(void) {
    // 等待之前的页表写入完成
    sfence_vma();
    
    // 设置SATP寄存器启用分页
    w_satp(MAKE_SATP(kernel_pagetable));
    
    // 刷新TLB
    sfence_vma();
}

// 页表遍历函数
// 返回虚拟地址va对应的页表项指针
// 如果alloc=1且页表不存在，则创建页表
pte_t* walk(pagetable_t pagetable, uint64 va, int alloc) {
    if(va >= MAXVA)
        panic("walk");
    
    for(int level = 2; level > 0; level--) {
        pte_t *pte = &pagetable[PX(level, va)];
        if(*pte & PTE_V) {
            pagetable = (pagetable_t)PTE2PA(*pte);
        } else {
            if(!alloc || (pagetable = (pagetable_t)kalloc()) == 0)
                return 0;
            memset(pagetable, 0, PGSIZE);
            *pte = PA2PTE(pagetable) | PTE_V;
        }
    }
    return &pagetable[PX(0, va)];
    
}

// 查找虚拟地址对应的物理地址
uint64 walkaddr(pagetable_t pagetable, uint64 va) {
    pte_t *pte;
    uint64 pa;
    
    if(va >= MAXVA)
        return 0;
    
    pte = walk(pagetable, va, 0);
    if(pte == 0)
        return 0;
    if((*pte & PTE_V) == 0)
        return 0;
    if((*pte & PTE_U) == 0)
        return 0;
    pa = PTE2PA(*pte);
    return pa;
}

// 创建页表映射
// va和pa必须页对齐，sz必须是页大小的倍数
int mappages(pagetable_t pagetable, uint64 va, uint64 sz, uint64 pa, int perm) {
    uint64 a, last;
    pte_t *pte;
    
    if(sz == 0)
        panic("mappages: size");
    
    a = PGROUNDDOWN(va);
    last = PGROUNDDOWN(va + sz - 1);
    for(;;) {
        if((pte = walk(pagetable, a, 1)) == 0)
            return -1;
        // 只检查最终页表项是否已经映射
        if(*pte & PTE_V) {
            // 如果已经映射，检查是否是相同的物理地址
            if(PTE2PA(*pte) != pa) {
                panic("mappages: remap");
            }
            // 如果是相同地址，更新权限位
            *pte = PA2PTE(pa) | perm | PTE_V;
        } else {
            *pte = PA2PTE(pa) | perm | PTE_V;
        }
        if(a == last)
            break;
        a += PGSIZE;
        pa += PGSIZE;
    }
    return 0;
}

// 取消页表映射
void unmappages(pagetable_t pagetable, uint64 va, uint64 sz, int do_free) {
    uint64 a, last;
    pte_t *pte;
    
    if(sz == 0)
        panic("unmappages: size");
    
    a = PGROUNDDOWN(va);
    last = PGROUNDDOWN(va + sz - 1);
    for(;;) {
        if((pte = walk(pagetable, a, 0)) == 0)
            panic("unmappages: walk");
        if((*pte & PTE_V) == 0)
            panic("unmappages: not mapped");
        if(PTE_FLAGS(*pte) == PTE_V)
            panic("unmappages: not a leaf");
        if(do_free)
            kfree((void*)PTE2PA(*pte));
        *pte = 0;
        if(a == last)
            break;
        a += PGSIZE;
    }
}

// 复制用户内存到内核
int copyout(pagetable_t pagetable, uint64 dstva, char *src, uint64 len) {
    uint64 n, va0, pa0;
    
    while(len > 0) {
        va0 = PGROUNDDOWN(dstva);
        pa0 = walkaddr(pagetable, va0);
        if(pa0 == 0)
            return -1;
        n = PGSIZE - (dstva - va0);
        if(n > len)
            n = len;
        memmove((void *)(pa0 + (dstva - va0)), src, n);
        
        len -= n;
        src += n;
        dstva = va0 + PGSIZE;
    }
    return 0;
}

// 复制内核内存到用户
int copyin(pagetable_t pagetable, char *dst, uint64 srcva, uint64 len) {
    uint64 n, va0, pa0;
    
    while(len > 0) {
        va0 = PGROUNDDOWN(srcva);
        pa0 = walkaddr(pagetable, va0);
        if(pa0 == 0)
            return -1;
        n = PGSIZE - (srcva - va0);
        if(n > len)
            n = len;
        memmove(dst, (void *)(pa0 + (srcva - va0)), n);
        
        len -= n;
        dst += n;
        srcva = va0 + PGSIZE;
    }
    return 0;
}

// 复制用户字符串到内核
int copyinstr(pagetable_t pagetable, char *dst, uint64 srcva, uint64 max) {
    uint64 n, va0, pa0;
    int got_null = 0;
    
    while(got_null == 0 && max > 0) {
        va0 = PGROUNDDOWN(srcva);
        pa0 = walkaddr(pagetable, va0);
        if(pa0 == 0)
            return -1;
        n = PGSIZE - (srcva - va0);
        if(n > max)
            n = max;
        
        char *p = (char *) (pa0 + (srcva - va0));
        while(n > 0) {
            if(*p == '\0') {
                *dst = '\0';
                got_null = 1;
                break;
            } else {
                *dst = *p;
            }
            --n;
            --max;
            p++;
            dst++;
        }
        
        srcva = va0 + PGSIZE;
    }
    if(got_null) {
        return 0;
    } else {
        return -1;
    }
}

// 页表调试功能
void dump_pagetable(pagetable_t pt, int level) {
    if(level > 2) return;
    
    volatile char *uart = (volatile char *)UART_BASE;
    *uart = 'L'; *uart = '0' + level; *uart = ':';
    
    for(int i = 0; i < 512; i++) {
        pte_t pte = pt[i];
        if(pte & PTE_V) {
            uint64 pa = PTE2PA(pte);
            *uart = 'V'; *uart = '0' + (i % 10);
            *uart = 'P'; *uart = '0' + ((pa >> 12) % 10);
            
            if(level > 0) {
                // 递归打印下级页表
                dump_pagetable((pagetable_t)pa, level - 1);
            }
        }
    }
}

// 销毁页表
void destroy_pagetable(pagetable_t pt) {
    if(pt == 0) return;
    
    // 遍历页表项
    for(int i = 0; i < 512; i++) {
        pte_t pte = pt[i];
        if(pte & PTE_V) {
            uint64 pa = PTE2PA(pte);
            // 如果是中间级页表，递归销毁
            if((pte & (PTE_R | PTE_W | PTE_X)) == 0) {
                destroy_pagetable((pagetable_t)pa);
            }
        }
    }
    
    // 释放页表本身
    kfree(pt);
}

// 检查页表映射
int check_pagetable_mapping(pagetable_t pt, uint64 va, uint64 expected_pa) {
    pte_t *pte = walk(pt, va, 0);
    if(pte == 0 || (*pte & PTE_V) == 0) {
        return 0; // 未映射
    }
    
    uint64 actual_pa = PTE2PA(*pte);
    return actual_pa == expected_pa;
}

// 简单的panic函数
void panic(char *s) {
    // 输出错误信息到UART
    volatile char *uart = (volatile char *)UART_BASE;
    while(*s) {
        *uart = *s++;
    }
    *uart = '\n';
    
    // 死循环
    for(;;) {
        asm volatile("wfi");
    }
}

// 复制用户内存
int uvmcopy(pagetable_t old, pagetable_t new, uint64 sz) {
    pte_t *pte;
    uint64 pa, i;
    uint flags;
    char *mem;

    for(i = 0; i < sz; i += PGSIZE){
        if((pte = walk(old, i, 0)) == 0)
            panic("uvmcopy: pte should exist");
        if((*pte & PTE_V) == 0)
            panic("uvmcopy: page not present");
        pa = PTE2PA(*pte);
        flags = PTE_FLAGS(*pte);
        if((mem = kalloc()) == 0)
            goto err;
        memmove(mem, (char*)pa, PGSIZE);
        if(mappages(new, i, PGSIZE, (uint64)mem, flags) != 0){
            kfree(mem);
            goto err;
        }
    }
    return 0;

 err:
    // 清理已分配的内存
    for(i = 0; i < sz; i += PGSIZE) {
        if((pte = walk(new, i, 0)) != 0) {
            pa = PTE2PA(*pte);
            kfree((void*)pa);
            *pte = 0;
        }
    }
    return -1;
}

// 释放页表
void freepagetable(pagetable_t pagetable, uint64 sz) {
    if(sz > 0)
        uvmunmap(pagetable, 0, sz, 1);
    destroy_pagetable(pagetable);
}

// 取消映射
void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int do_free) {
    uint64 a;
    pte_t *pte;

    if((va % PGSIZE) != 0)
        panic("uvmunmap: not aligned");

    for(a = va; a < va + npages * PGSIZE; a += PGSIZE){
        if((pte = walk(pagetable, a, 0)) == 0)
            panic("uvmunmap: walk");
        if((*pte & PTE_V) == 0)
            panic("uvmunmap: not mapped");
        if(PTE_FLAGS(*pte) == PTE_V)
            panic("uvmunmap: not a leaf");
        if(do_free){
            uint64 pa = PTE2PA(*pte);
            kfree((void*)pa);
        }
        *pte = 0;
    }
}

// 安全字符串复制
int safestrcpy(char *s, char *t, int n) {
    char *os;

    os = s;
    if(n <= 0)
        return -1;
    while(--n > 0 && (*s++ = *t++) != 0)
        ;
    *s = 0;
    return s - os;
}

// copyout函数已在前面定义

// 内存复制函数

// memmove函数已在kalloc.c中定义