#ifndef BUF_H
#define BUF_H

#include "types.h"
#include "fs.h"
#include "sleeplock.h"

// 缓冲区结构
struct buf {
  int valid;   // 数据是否已从磁盘读取？
  int disk;    // 磁盘是否"拥有"此缓冲区？
  uint dev;
  uint blockno;
  struct sleeplock lock;
  uint refcnt;
  struct buf *prev; // LRU缓存列表
  struct buf *next;
  uchar data[BSIZE];
};

// 缓冲区缓存函数声明
void binit(void);
struct buf* bread(uint dev, uint blockno);
void bwrite(struct buf *b);
void brelse(struct buf *b);
void bpin(struct buf *b);
void bunpin(struct buf *b);

#endif
