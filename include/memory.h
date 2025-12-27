#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

// 物理内存分配器函数
void kinit(void);
void* kalloc(void);
void kfree(void*);
void get_memory_stats(uint64 *total, uint64 *free, uint64 *allocated);
int check_memory_leak(void);

// 虚拟内存管理函数
void kvminit(void);
void kvminithart(void);
pagetable_t kvmmake(void);
void kvmmap(pagetable_t, uint64, uint64, uint64, int);

// 页表操作函数
pte_t* walk(pagetable_t, uint64, int);
uint64 walkaddr(pagetable_t, uint64);
int mappages(pagetable_t, uint64, uint64, uint64, int);
void unmappages(pagetable_t, uint64, uint64, int);
void dump_pagetable(pagetable_t, int);
void destroy_pagetable(pagetable_t);
int check_pagetable_mapping(pagetable_t, uint64, uint64);

// 内存复制函数
int copyout(pagetable_t, uint64, char*, uint64);
int copyin(pagetable_t, char*, uint64, uint64);
int copyinstr(pagetable_t, char*, uint64, uint64);

// 工具函数
void* memset(void*, int, uint);
void* memmove(void*, const void*, uint);
void* memcpy(void*, const void*, uint);
int memcmp(const void*, const void*, uint);

// 字符串函数
char* strncpy(char*, const char*, int);
int strncmp(const char*, const char*, int);
int strlen(const char*);
int strcmp(const char*, const char*);

// 错误处理
void panic(char*);

// SBI调用
uint64 get_time(void);
void sbi_set_timer(uint64 time);

// 测试函数
void run_exp3_tests(void);

#endif
