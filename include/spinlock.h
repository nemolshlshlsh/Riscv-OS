#ifndef SPINLOCK_H
#define SPINLOCK_H

#include "types.h"

// 前向声明
struct cpu;

// 互斥自旋锁
struct spinlock {
  uint locked;       // 锁是否被持有？

  // 调试信息：
  char *name;        // 锁的名称
  struct cpu *cpu;   // 持有锁的CPU
};

// 自旋锁函数声明
void initlock(struct spinlock *lk, char *name);
void acquire(struct spinlock *lk);
void release(struct spinlock *lk);
int holding(struct spinlock *lk);

#endif
