#ifndef INODE_H
#define INODE_H

#include "types.h"
#include "fs.h"
#include "sleeplock.h"

// 内存中的inode结构
struct inode {
  uint dev;           // 设备号
  uint inum;          // inode号
  int ref;            // 引用计数
  struct sleeplock lock; // 保护inode内容
  int valid;          // inode是否已从磁盘读取？
  
  // 从磁盘拷贝的内容
  short type;         // 文件类型
  short major;        // 主设备号
  short minor;        // 次设备号
  short nlink;        // 链接数
  uint size;          // 文件大小
  uint addrs[NDIRECT+1]; // 数据块地址
};

// inode表结构
struct itable {
  struct spinlock lock;
  struct inode inode[NINODE];
};

extern struct itable itable;

// inode操作函数声明
void iinit(void);
struct inode* ialloc(uint dev, short type);
void iupdate(struct inode *ip);
struct inode* iget(uint dev, uint inum);
struct inode* idup(struct inode *ip);
void iput(struct inode *ip);
void iunlockput(struct inode *ip);
void itrunc(struct inode *ip);
void stati(struct inode *ip, struct stat *st);
int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n);
int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n);
struct inode* namei(char *path);
struct inode* nameiparent(char *path, char *name);
int dirlink(struct inode *dp, char *name, uint inum);
struct inode* dirlookup(struct inode *dp, char *name, uint *poff);

#endif
