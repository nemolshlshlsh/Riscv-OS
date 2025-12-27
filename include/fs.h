#ifndef FS_H
#define FS_H

#include "types.h"

// 文件系统魔数
#define FSMAGIC 0x10203040

// 块大小
#define BSIZE 1024

// 根目录inode号
#define ROOTINO 1

// 磁盘布局:
// [ boot block | super block | log | inode blocks | free bit map | data blocks]
//
// 超级块描述磁盘布局
struct superblock {
  uint magic;        // 必须是FSMAGIC
  uint size;         // 文件系统镜像大小（块数）
  uint nblocks;      // 数据块数量
  uint ninodes;      // inode数量
  uint nlog;         // 日志块数量
  uint logstart;     // 第一个日志块的块号
  uint inodestart;   // 第一个inode块的块号
  uint bmapstart;    // 第一个空闲位图块的块号
};

// 直接块数量
#define NDIRECT 12
// 间接块中的块数
#define NINDIRECT (BSIZE / sizeof(uint))
// 最大文件大小（块数）
#define MAXFILE (NDIRECT + NINDIRECT)

// 磁盘上的inode结构
struct dinode {
  short type;           // 文件类型
  short major;          // 主设备号（仅T_DEVICE）
  short minor;          // 次设备号（仅T_DEVICE）
  short nlink;          // 文件系统中指向此inode的链接数
  uint size;            // 文件大小（字节）
  uint addrs[NDIRECT+1]; // 数据块地址
};

// 每个块的inode数
#define IPB (BSIZE / sizeof(struct dinode))

// 包含inode i的块
#define IBLOCK(i, sb) ((i) / IPB + sb.inodestart)

// 每块的位图位数
#define BPB (BSIZE*8)

// 包含块b的位图的块
#define BBLOCK(b, sb) ((b)/BPB + sb.bmapstart)

// 目录是包含dirent结构序列的文件
#define DIRSIZ 14

// 目录项结构
struct dirent {
  ushort inum;
  char name[DIRSIZ];
};

// 文件类型
#define T_DIR  1   // 目录
#define T_FILE 2   // 文件
#define T_DEVICE 3 // 设备

// 文件系统函数声明
void fsinit(int dev);
void readsb(int dev, struct superblock *sb);
void bzero(int dev, int bno);
uint balloc(uint dev);
void bfree(int dev, uint b);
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
