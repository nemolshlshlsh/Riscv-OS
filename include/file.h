#ifndef FILE_H
#define FILE_H

#include "types.h"
#include "fs.h"
#include "spinlock.h"

// 文件结构
struct file {
  enum { FD_NONE, FD_PIPE, FD_INODE, FD_DEVICE } type;
  int ref; // 引用计数
  char readable;
  char writable;
  struct pipe *pipe; // FD_PIPE
  struct inode *ip;  // FD_INODE和FD_DEVICE
  uint off;          // FD_INODE
  short major;       // FD_DEVICE
};

// 文件描述符表结构
struct ftable {
  struct spinlock lock;
  struct file file[NFILE];
};

extern struct ftable ftable;

// 文件操作函数声明
struct file* filealloc(void);
void fileclose(struct file *f);
struct file* filedup(struct file *f);
int fileread(struct file *f, uint64 addr, int n);
int filewrite(struct file *f, uint64 addr, int n);
int filestat(struct file *f, uint64 addr);

#endif
