#ifndef DEFS_H
#define DEFS_H

#include "types.h"

// 前向声明
struct buf;
struct context;
struct file;
struct inode;
struct pipe;
struct proc;
struct spinlock;
struct sleeplock;
struct stat;
struct superblock;

// 基本函数
void panic(char*);
void printf(const char*, ...);
int strlen(const char*);
int strncmp(const char*, const char*, int);
void* memset(void*, int, uint);
void* memmove(void*, const void*, uint);
int memcmp(const void*, const void*, uint);

// 进程相关
struct proc* myproc(void);
void sleep(void*, struct spinlock*);
void wakeup(void*);

// 锁相关（声明仅在spinlock.h中，避免重复声明冲突）
void initlock(struct spinlock*, char*);
void acquire(struct spinlock*);
void release(struct spinlock*);
void initsleeplock(struct sleeplock*, char*);
void acquiresleep(struct sleeplock*);
void releasesleep(struct sleeplock*);
int holdingsleep(struct sleeplock*);

// 内存管理
void* kalloc(void);
void kfree(void*);
void kinit(void);

// 页表相关
int either_copyout(int user_dst, uint64 dst, void *src, uint64 len);
int either_copyin(void *dst, int user_src, uint64 src, uint64 len);

// 文件系统相关
void binit(void);
// 磁盘驱动
void disk_init(void);
void disk_rw(struct buf *b, int write);
void disk_get_stats(uint64 *reads, uint64 *writes);
void disk_reset_stats(void);
struct buf* bread(uint, uint);
void brelse(struct buf*);
void bwrite(struct buf*);
void bpin(struct buf*);
void bunpin(struct buf*);

void fsinit(int);
int dirlink(struct inode*, char*, uint);
struct inode* dirlookup(struct inode*, char*, uint*);
struct inode* ialloc(uint, short);
struct inode* idup(struct inode*);
void iinit(void);
void ilock(struct inode*);
void iput(struct inode*);
void iunlock(struct inode*);
void iunlockput(struct inode*);
void iupdate(struct inode*);
int namecmp(const char*, const char*);
struct inode* namei(char*);
struct inode* nameiparent(char*, char*);
int readi(struct inode*, int, uint64, uint, uint);
void stati(struct inode*, struct stat*);
int writei(struct inode*, int, uint64, uint, uint);
void itrunc(struct inode*);
uint bmap(struct inode*, uint);
char* skipelem(char*, char*);

void initlog(int, struct superblock*);
void log_write(struct buf*);
void begin_op(void);
void end_op(void);
void print_log(void);
void export_log_to_text(void);

struct file* filealloc(void);
void fileclose(struct file*);
struct file* filedup(struct file*);
void fileinit(void);
int fileread(struct file*, uint64, int);
int filestat(struct file*, uint64);
int filewrite(struct file*, uint64, int);

// 设备相关
struct devsw {
  int (*read)(int, uint64, int);
  int (*write)(int, uint64, int);
};
extern struct devsw devsw[];

// 中断相关
void intr_on(void);
void intr_off(void);
int intr_get(void);
void push_off(void);
void pop_off(void);

// 文件系统回收
void ireclaim(int);

// 设备相关
void consoleinit(void);
void consoleintr(int);
void consputc(int);
int consolewrite(int, uint64, int);
int consoleread(int, uint64, int);

// 管道相关
int pipealloc(struct file**, struct file**);
void pipeclose(struct pipe*, int);
int pipewrite(struct pipe*, uint64, int);
int piperead(struct pipe*, uint64, int);

// 系统调用相关
void syscall(void);
int argint(int, int*);
int argaddr(int, uint64*);
int argstr(int, char*, int);
int fetchstr(uint64, char*, int);
int fetchaddr(uint64, uint64*);

// 进程相关
void procinit(void);
struct proc* allocproc(void);
void freeproc(struct proc*);
int fork(void);
void exit(int);
int wait(int*);
void yield(void);
void scheduler(void);
void sched(void);
void swtch(struct context*, struct context*);
int growproc(int);
struct proc* myproc(void);
struct cpu* mycpu(void);
void wakeup(void*);
void sleep(void*, struct spinlock*);

// 虚拟内存相关
void kvminit(void);
void kvminithart(void);
pagetable_t kvmmake(void);
void kvmmap(pagetable_t, uint64, uint64, uint64, int);
pte_t* walk(pagetable_t, uint64, int);
uint64 walkaddr(pagetable_t, uint64);
int mappages(pagetable_t, uint64, uint64, uint64, int);
void unmappages(pagetable_t, uint64, uint64, int);
int copyout(pagetable_t, uint64, char*, uint64);
int copyin(pagetable_t, char*, uint64, uint64);
int copyinstr(pagetable_t, char*, uint64, uint64);

// 测试函数
void test_filesystem(void);

#endif
