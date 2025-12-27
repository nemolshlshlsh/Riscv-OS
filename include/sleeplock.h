#ifndef SLEEPLOCK_H
#define SLEEPLOCK_H

#include "types.h"
#include "spinlock.h"

// 睡眠锁结构
struct sleeplock {
  uint locked;       // 锁是否被持有？
  struct spinlock lk; // 保护此睡眠锁的旋转锁
  
  // 调试信息
  char *name;        // 锁的名称
  int pid;           // 持有锁的进程
};

// 睡眠锁函数声明
void initsleeplock(struct sleeplock *lk, char *name);
void acquiresleep(struct sleeplock *lk);
void releasesleep(struct sleeplock *lk);
int holdingsleep(struct sleeplock *lk);

#endif
