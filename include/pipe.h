#ifndef PIPE_H
#define PIPE_H

#include "types.h"
#include "spinlock.h"

// 管道结构
struct pipe {
  struct spinlock lock;
  char data[PIPESIZE];
  uint nread;     // 已读取的字节数
  uint nwrite;    // 已写入的字节数
  int readopen;   // 读端是否打开
  int writeopen;  // 写端是否打开
};

// 管道大小
#define PIPESIZE 512

// 管道操作函数声明
int pipealloc(struct file **f0, struct file **f1);
void pipeclose(struct pipe *pi, int writable);
int pipewrite(struct pipe *pi, uint64 addr, int n);
int piperead(struct pipe *pi, uint64 addr, int n);

#endif
