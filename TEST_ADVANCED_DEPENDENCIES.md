# test_advanced.c 依赖库文件清单

本文档列出 `kernel/test_advanced.c` 中使用的所有关键库文件（.c文件）及其提供的函数。

## 1. 内存管理库

### 1.1 kernel/mm/kalloc.c
**功能**: 物理内存分配器，管理内核物理内存的分配和释放

**提供的函数**:
- `void* kalloc(void)` - 分配一个物理页面（4KB）
- `void kfree(void *pa)` - 释放一个物理页面
- `void get_memory_stats(uint64 *total, uint64 *free, uint64 *allocated)` - 获取内存统计信息
- `int check_memory_leak(void)` - 检查是否存在内存泄漏
- `void acquire(struct spinlock *lk)` - 获取自旋锁
- `void release(struct spinlock *lk)` - 释放自旋锁
- `void initlock(struct spinlock *lk, char *name)` - 初始化自旋锁

**在test_advanced.c中的使用**:
- `test_pagetable_debug()`: 使用 `kalloc()` 分配页表和物理页面
- `test_memory_statistics()`: 使用 `kalloc()`, `kfree()`, `get_memory_stats()`, `check_memory_leak()`
- `test_pagetable_destruction()`: 使用 `kalloc()` 分配页表
- `test_memory_performance()`: 使用 `kalloc()`, `kfree()`, `r_time()` 测试性能
- `test_pagetable_performance()`: 使用 `kalloc()`, `kfree()` 分配测试数据
- `test_priority_scheduling_demo()`: 间接使用（通过 `allocproc()` 分配进程资源）

### 1.2 kernel/mm/vm.c
**功能**: 虚拟内存管理，实现页表操作和地址转换

**提供的函数**:
- `int mappages(pagetable_t pagetable, uint64 va, uint64 sz, uint64 pa, int perm)` - 创建页表映射
- `void unmappages(pagetable_t pagetable, uint64 va, uint64 sz, int do_free)` - 取消页表映射
- `void destroy_pagetable(pagetable_t pt)` - 销毁页表及其所有映射
- `int check_pagetable_mapping(pagetable_t pt, uint64 va, uint64 expected_pa)` - 检查页表映射是否正确
- `uint64 walkaddr(pagetable_t pagetable, uint64 va)` - 将虚拟地址转换为物理地址
- `int safestrcpy(char *s, char *t, int n)` - 安全字符串复制函数

**在test_advanced.c中的使用**:
- `test_pagetable_debug()`: 使用 `mappages()`, `unmappages()`, `destroy_pagetable()`, `check_pagetable_mapping()`
- `test_pagetable_destruction()`: 使用 `mappages()`, `destroy_pagetable()`
- `test_pagetable_performance()`: 使用 `mappages()`, `walkaddr()`, `destroy_pagetable()`
- `test_priority_scheduling_demo()`: 使用 `safestrcpy()` 复制进程名称

## 2. 进程管理库

### 2.1 kernel/proc/proc.c
**功能**: 进程管理核心实现，包括进程创建、销毁和调度

**提供的函数**:
- `struct proc* allocproc(void)` - 分配一个新的进程结构体
- `void freeproc(struct proc *p)` - 释放进程资源（页表、内核栈、陷阱帧等）

**在test_advanced.c中的使用**:
- `test_priority_scheduling_demo()`: 
  - 使用 `allocproc()` 创建5个测试进程
  - 使用 `freeproc()` 清理测试进程

**相关常量定义** (在 `include/proc.h` 中):
- `MAXPRIORITY` (10) - 最大优先级
- `MINPRIORITY` (1) - 最小优先级
- `DEFAULT_PRIORITY` (5) - 默认优先级
- `TIMESLICE` (10) - 时间片大小（ticks）
- `PRIORITY_BOOST_INTERVAL` (100) - 优先级提升间隔（ticks）

## 3. 工具函数库

### 3.1 kernel/string.c
**功能**: 字符串和内存操作函数

**提供的函数**:
- `void* memset(void *s, int c, size_t n)` - 将内存区域设置为指定值

**在test_advanced.c中的使用**:
- `test_pagetable_debug()`: 使用 `memset()` 清零页表
- `test_pagetable_destruction()`: 使用 `memset()` 清零页表
- `test_pagetable_performance()`: 使用 `memset()` 清零页表

### 3.2 kernel/printf.c
**功能**: 格式化输出函数

**提供的函数**:
- `int printf(const char *fmt, ...)` - 格式化输出到UART

**在test_advanced.c中的使用**:
- 所有测试函数都使用 `printf()` 输出测试结果和调试信息

## 4. 时间相关函数

### 4.1 include/riscv.h
**功能**: RISC-V架构相关定义和内联函数

**提供的函数** (内联函数):
- `static inline uint64 r_time()` - 读取系统时钟计数器（cycles）

**在test_advanced.c中的使用**:
- `test_memory_performance()`: 使用 `r_time()` 测量分配和释放性能
- `test_pagetable_performance()`: 使用 `r_time()` 测量页表操作性能

### 4.2 kernel/trap/trap.c
**功能**: 中断和异常处理，包含系统时钟管理

**提供的全局变量**:
- `uint ticks` - 系统时钟滴答计数
- `struct spinlock tickslock` - 保护ticks的锁

**在test_advanced.c中的使用**:
- `test_priority_scheduling_demo()`: 
  - 使用 `extern uint ticks` 获取当前系统时间
  - 使用 `extern struct spinlock tickslock` 保护ticks访问
  - 用于计算进程等待时间和优先级提升

## 5. 头文件依赖

### 5.1 include/riscv.h
**提供的定义**:
- RISC-V寄存器定义
- 页表相关宏（`PGSIZE`, `PTE_R`, `PTE_W`, `PTE_X`, `PTE_U`等）
- 地址空间定义（`KERNBASE`, `MAXVA`等）
- `r_time()` 内联函数

### 5.2 include/types.h
**提供的定义**:
- 基本数据类型（`uint64`, `uint`, `int64`, `int`等）

### 5.3 include/memory.h
**提供的定义**:
- 内存管理相关类型和函数声明
- `pagetable_t` 类型定义

### 5.4 include/proc.h
**提供的定义**:
- `struct proc` 进程结构体定义
- 进程状态常量（`UNUSED`, `USED`, `RUNNABLE`, `RUNNING`等）
- 优先级相关常量（`MAXPRIORITY`, `MINPRIORITY`, `DEFAULT_PRIORITY`, `TIMESLICE`, `PRIORITY_BOOST_INTERVAL`）

### 5.5 include/printf.h
**提供的定义**:
- `printf()` 函数声明

### 5.6 include/trap.h
**提供的定义**:
- 陷阱和中断相关定义

## 6. 函数调用关系图

```
test_advanced.c
├── test_pagetable_debug()
│   ├── kalloc() [kalloc.c]
│   ├── memset() [string.c]
│   ├── mappages() [vm.c]
│   ├── check_pagetable_mapping() [vm.c]
│   ├── unmappages() [vm.c]
│   ├── destroy_pagetable() [vm.c]
│   └── printf() [printf.c]
│
├── test_memory_statistics()
│   ├── get_memory_stats() [kalloc.c]
│   ├── kalloc() [kalloc.c]
│   ├── kfree() [kalloc.c]
│   ├── check_memory_leak() [kalloc.c]
│   └── printf() [printf.c]
│
├── test_pagetable_destruction()
│   ├── kalloc() [kalloc.c]
│   ├── memset() [string.c]
│   ├── mappages() [vm.c]
│   ├── destroy_pagetable() [vm.c]
│   └── printf() [printf.c]
│
├── test_memory_performance()
│   ├── r_time() [riscv.h]
│   ├── kalloc() [kalloc.c]
│   ├── kfree() [kalloc.c]
│   └── printf() [printf.c]
│
├── test_pagetable_performance()
│   ├── kalloc() [kalloc.c]
│   ├── memset() [string.c]
│   ├── mappages() [vm.c]
│   ├── walkaddr() [vm.c]
│   ├── kfree() [kalloc.c]
│   ├── destroy_pagetable() [vm.c]
│   ├── r_time() [riscv.h]
│   └── printf() [printf.c]
│
└── test_priority_scheduling_demo()
    ├── printf() [printf.c]
    ├── allocproc() [proc.c]
    │   └── kalloc() [kalloc.c] (间接调用)
    ├── acquire() [kalloc.c]
    ├── release() [kalloc.c]
    ├── safestrcpy() [vm.c]
    ├── ticks, tickslock [trap.c]
    ├── freeproc() [proc.c]
    │   └── kfree() [kalloc.c] (间接调用)
    └── MAXPRIORITY, MINPRIORITY, DEFAULT_PRIORITY, TIMESLICE, PRIORITY_BOOST_INTERVAL [proc.h]
```

## 7. 总结

`test_advanced.c` 主要依赖以下核心库文件：

1. **内存管理**: `kernel/mm/kalloc.c`, `kernel/mm/vm.c`
2. **进程管理**: `kernel/proc/proc.c`
3. **工具函数**: `kernel/string.c`, `kernel/printf.c`
4. **时间管理**: `include/riscv.h` (内联函数), `kernel/trap/trap.c` (全局变量)

这些库文件共同提供了：
- 物理内存分配和释放
- 虚拟内存和页表管理
- 进程创建和销毁
- 字符串和内存操作
- 格式化输出
- 时间测量和系统时钟访问
- 同步原语（自旋锁）

通过这些库，`test_advanced.c` 实现了：
- 页表调试和性能测试
- 内存统计和泄漏检测
- 优先级调度系统演示
- 内存和页表操作性能测试

