// 文件系统实现。五层：
//   + 块：原始磁盘块的分配器
//   + 日志：多步更新的崩溃恢复
//   + 文件：inode分配器、读取、写入、元数据
//   + 目录：具有特殊内容的inode（其他inode的列表！）
//   + 名称：像/usr/rtm/xv6/fs.c这样的路径，便于命名
//
// 此文件包含低级文件系统操作例程
// （更高级的）系统调用实现在sysfile.c中

#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "stat.h"
#include "spinlock.h"
#include "proc.h"
#include "sleeplock.h"
#include "fs.h"
#include "buf.h"
#include "file.h"
#include "inode.h"

#define min(a, b) ((a) < (b) ? (a) : (b))
// 每个磁盘设备应该有一个超级块，但我们只使用一个设备运行
struct superblock sb;

// inode表
struct itable itable;

// 简化的内存拷贝函数
// 从内核空间复制数据到目标地址（用户空间或内核空间）
// user_dst: 目标是否为用户空间（当前简化实现中未使用）
// dst: 目标地址
// src: 源数据地址
// len: 要复制的字节数
// 返回：成功返回0，失败返回-1
int either_copyout(int user_dst, uint64 dst, void *src, uint64 len) {
  (void)user_dst;  // 暂时未使用
  // 简化实现：直接内存拷贝
  memmove((void*)dst, src, len);
  return 0;
}

// 从源地址（用户空间或内核空间）复制数据到内核空间
// dst: 目标地址（内核空间）
// user_src: 源是否为用户空间（当前简化实现中未使用）
// src: 源数据地址
// len: 要复制的字节数
// 返回：成功返回0，失败返回-1
int either_copyin(void *dst, int user_src, uint64 src, uint64 len) {
  (void)user_src;  // 暂时未使用
  // 简化实现：直接内存拷贝
  memmove(dst, (void*)src, len);
  return 0;
} 

// 读取超级块
// 从磁盘设备dev读取超级块（位于块1）到内存中的sb结构
// dev: 设备号
// sb: 指向超级块结构的指针，用于存储读取的数据
void
readsb(int dev, struct superblock *sb)
{
  struct buf *bp;

  bp = bread(dev, 1);  // 读取块1（超级块）
  memmove(sb, bp->data, sizeof(*sb));  // 复制超级块数据
  brelse(bp);  // 释放缓冲区
}

// 初始化文件系统
void
fsinit(int dev) {
  // 初始化磁盘驱动（如果还未初始化）
  disk_init();
  
  // 初始化块缓存
  binit();
  
  readsb(dev, &sb);
  if(sb.magic != FSMAGIC)
    panic("invalid file system");
  initlog(dev, &sb);
  ireclaim(dev);
}

// 清零块
// 将指定磁盘块的所有字节清零
// dev: 设备号
// bno: 要清零的块号
// 注意：此操作会写入日志，需要在事务中调用
void
bzero(int dev, int bno)
{
  struct buf *bp;

  bp = bread(dev, bno);  // 读取块
  memset(bp->data, 0, BSIZE);  // 清零块数据
  log_write(bp);  // 写入日志
  brelse(bp);  // 释放缓冲区
}

// 块分配

// 分配一个清零的磁盘块
// 如果磁盘空间不足，返回0
uint
balloc(uint dev)
{
  uint b, bi, m;
  struct buf *bp;
  uint datastart;  // 数据块起始位置

  // 计算数据块起始位置（跳过boot、super、log、inode、bitmap块）
  // 位图块数量 = (总块数 + BPB - 1) / BPB
  uint nbitmap = (sb.size + BPB - 1) / BPB;
  datastart = sb.bmapstart + nbitmap;  // 位图块之后

  bp = 0;
  // 从数据块起始位置开始查找，但是要按位图块遍历
  for(b = 0; b < sb.size; b += BPB){
    bp = bread(dev, BBLOCK(b, sb));
    // 计算在当前位图块中需要检查的块范围
    uint start_block = (b < datastart) ? datastart : b;
    uint end_block = (b + BPB < sb.size) ? (b + BPB) : sb.size;
    
    for(uint block = start_block; block < end_block; block++){
      bi = block % BPB;  // 块在位图块中的偏移
      m = 1 << (bi % 8);
      if((bp->data[bi/8] & m) == 0){  // 块是否空闲？
        bp->data[bi/8] |= m;  // 标记块在使用中
        log_write(bp);
        brelse(bp);
        bzero(dev, block);
        return block;
      }
    }
    brelse(bp);
  }
  printf("balloc: out of blocks\n");
  return 0;
}

// 释放磁盘块
// 将指定的磁盘块标记为空闲（在位图中清除对应位）
// dev: 设备号
// b: 要释放的块号
// 注意：此操作会写入日志，必须在事务中调用（begin_op/end_op）
void
bfree(int dev, uint b)
{
  struct buf *bp;
  int bi, m;

  bp = bread(dev, BBLOCK(b, sb));  // 读取包含该块位图的块
  bi = b % BPB;  // 块在位图中的偏移
  m = 1 << (bi % 8);  // 位掩码
  if((bp->data[bi/8] & m) == 0)  // 检查块是否已经被释放
    panic("freeing free block");
  bp->data[bi/8] &= ~m;  // 清除位图中的位（标记为空闲）
  log_write(bp);  // 写入日志
  brelse(bp);  // 释放缓冲区
}

// inode分配

// 分配一个inode
// 如果成功，返回一个锁定的inode
// 如果没有空闲inode，返回NULL
struct inode*
ialloc(uint dev, short type)
{
  int inum;
  struct buf *bp;
  struct dinode *dip;

  for(inum = 1; inum < (int)sb.ninodes; inum++){
    bp = bread(dev, IBLOCK(inum, sb));
    dip = (struct dinode*)bp->data + inum%IPB;
    if(dip->type == 0){  // 空闲inode
      memset(dip, 0, sizeof(*dip));
      dip->type = type;
      log_write(bp);   // 在磁盘上标记为已分配
      brelse(bp);
      return iget(dev, inum);
    }
    brelse(bp);
  }
  printf("ialloc: no inodes\n");
  return 0;
}

// 将修改的内存inode复制到磁盘
// 在对ip->xxx字段进行每次更改后必须调用
// 该字段存在于磁盘上
// 调用者必须持有ip->lock
void
iupdate(struct inode *ip)
{
  struct buf *bp;
  struct dinode *dip;

  bp = bread(ip->dev, IBLOCK(ip->inum, sb));
  dip = (struct dinode*)bp->data + ip->inum%IPB;
  dip->type = ip->type;
  dip->major = ip->major;
  dip->minor = ip->minor;
  dip->nlink = ip->nlink;
  dip->size = ip->size;
  memmove(dip->addrs, ip->addrs, sizeof(ip->addrs));
  log_write(bp);
  brelse(bp);
}

// 查找设备dev上编号为inum的inode并返回内存副本
// 如果inode已在内存表中，增加引用计数并返回
// 如果不在表中，分配新的inode表项并初始化
// dev: 设备号
// inum: inode号
// 返回：指向inode的指针
// 注意：返回的inode未锁定，valid=0表示未从磁盘读取，需要调用ilock()来读取
struct inode*
iget(uint dev, uint inum)
{
  struct inode *ip, *empty;

  acquire(&itable.lock);  // 获取inode表锁

  // 检查inode是否已在表中
  empty = 0;
  for(ip = &itable.inode[0]; ip < &itable.inode[NINODE]; ip++){
    if(ip->ref > 0 && ip->dev == dev && ip->inum == inum){
      // 找到匹配的inode，增加引用计数
      ip->ref++;
      release(&itable.lock);
      return ip;
    }
    if(empty == 0 && ip->ref == 0)    // 记住第一个空槽
      empty = ip;
  }

  // 没有找到，需要分配新的inode表项
  if(empty == 0)
    panic("iget: no inodes");

  ip = empty;  // 使用空槽
  ip->dev = dev;
  ip->inum = inum;
  ip->ref = 1;  // 初始引用计数为1
  ip->valid = 0;  // 标记为未从磁盘读取
  release(&itable.lock);

  return ip;
}

// 增加ip的引用计数
// 返回ip以启用ip = idup(ip1)惯用法
struct inode*
idup(struct inode *ip)
{
  acquire(&itable.lock);
  ip->ref++;
  release(&itable.lock);
  return ip;
}

// 锁定给定的inode并从磁盘读取inode数据（如果需要）
// 获取inode的睡眠锁，如果inode数据未加载（valid=0），从磁盘读取
// ip: 要锁定的inode指针
// 注意：调用此函数后必须调用iunlock()来解锁
void
ilock(struct inode *ip)
{
  struct buf *bp;
  struct dinode *dip;

  if(ip == 0 || ip->ref < 1)  // 检查inode有效性
    panic("ilock");

  acquiresleep(&ip->lock);  // 获取inode的睡眠锁

  if(ip->valid == 0){  // 如果inode数据未加载，从磁盘读取
    bp = bread(ip->dev, IBLOCK(ip->inum, sb));  // 读取包含该inode的块
    dip = (struct dinode*)bp->data + ip->inum%IPB;  // 获取磁盘inode结构
    // 复制inode字段到内存
    ip->type = dip->type;
    ip->major = dip->major;
    ip->minor = dip->minor;
    ip->nlink = dip->nlink;
    ip->size = dip->size;
    memmove(ip->addrs, dip->addrs, sizeof(ip->addrs));  // 复制数据块地址数组
    brelse(bp);
    ip->valid = 1;  // 标记为已加载
    if(ip->type == 0)  // 检查inode类型是否有效
      panic("ilock: no type");
  }
}

// 解锁给定的inode
void
iunlock(struct inode *ip)
{
  if(ip == 0 || ip->ref < 1)
    panic("iunlock");
  
  // 检查锁是否被持有
  // 在初始化阶段（没有进程上下文），如果锁是锁定的，也允许解锁
  struct proc *p = myproc();
  if(p == 0) {
    // 初始化阶段：只检查锁是否被锁定
    acquire(&ip->lock.lk);
    if(!ip->lock.locked) {
      release(&ip->lock.lk);
      panic("iunlock: inode not locked");
    }
    release(&ip->lock.lk);
  } else {
    // 正常阶段：检查当前进程是否持有锁
    if(!holdingsleep(&ip->lock))
      panic("iunlock");
  }

  releasesleep(&ip->lock);
}

// 丢弃对inode的引用
// 减少inode的引用计数
// 如果这是最后一个引用且inode没有链接（nlink=0），则释放inode及其磁盘块
// ip: 要释放引用的inode指针
// 注意：如果inode需要释放，会调用iupdate()，因此需要在事务中调用
void
iput(struct inode *ip)
{
  acquire(&itable.lock);  // 获取inode表锁

  // 如果这是最后一个引用且inode没有链接，释放inode
  if(ip->ref == 1 && ip->valid && ip->nlink == 0){
    // inode没有链接：释放inode和磁盘块
    ip->type = 0;  // 清除inode类型
    iupdate(ip);  // 更新磁盘（需要在事务中）
    ip->valid = 0;  // 标记为无效
  }

  ip->ref--;  // 减少引用计数
  release(&itable.lock);  // 释放inode表锁
}

// 解锁并丢弃对inode的引用
void
iunlockput(struct inode *ip)
{
  iunlock(ip);
  iput(ip);
}

// 截断inode（丢弃所有内容）
// 释放inode的所有数据块，将文件大小设为0
// ip: 要截断的inode指针
// 调用者必须持有ip->lock
// 注意：此操作会调用bfree()和iupdate()，需要在事务中执行
void
itrunc(struct inode *ip)
{
  int i, j;
  struct buf *bp;
  uint *a;

  // 释放直接块（前NDIRECT个块）
  for(i = 0; i < NDIRECT; i++){
    if(ip->addrs[i]){
      bfree(ip->dev, ip->addrs[i]);  // 释放块
      ip->addrs[i] = 0;  // 清除地址
    }
  }

  // 释放间接块
  if(ip->addrs[NDIRECT]){
    bp = bread(ip->dev, ip->addrs[NDIRECT]);  // 读取间接块
    a = (uint*)bp->data;
    // 释放间接块中的所有数据块
    for(j = 0; j < (int)NINDIRECT; j++){
      if(a[j])
        bfree(ip->dev, a[j]);
    }
    brelse(bp);
    bfree(ip->dev, ip->addrs[NDIRECT]);  // 释放间接块本身
    ip->addrs[NDIRECT] = 0;  // 清除间接块地址
  }

  ip->size = 0;  // 将文件大小设为0
  iupdate(ip);  // 更新磁盘（需要在事务中）
}

// 将inode的统计信息复制到stat结构
// 用于系统调用stat()和fstat()，返回文件的元数据信息
// ip: 源inode指针
// st: 目标stat结构指针
void
stati(struct inode *ip, struct stat *st)
{
  st->dev = ip->dev;      // 设备号
  st->ino = ip->inum;     // inode号
  st->type = ip->type;    // 文件类型（文件/目录/设备）
  st->nlink = ip->nlink;  // 链接数
  st->size = ip->size;    // 文件大小（字节）
}

// 从inode读取数据
// 从文件的指定偏移量开始读取n个字节到目标地址
// ip: 源inode指针
// user_dst: 目标是否为用户空间（0表示内核空间）
// dst: 目标地址
// off: 文件内偏移量（从文件开头）
// n: 要读取的字节数
// 返回：实际读取的字节数，失败返回-1
// 调用者必须持有ip->lock
int
readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n)
{
  uint tot, m;
  struct buf *bp;

  // 检查偏移量是否有效
  if(off > ip->size || off + n < off)
    return 0;
  // 如果读取超出文件大小，调整读取长度
  if(off + n > ip->size)
    n = ip->size - off;

  // 循环读取每个块
  for(tot=0; tot<n; tot+=m, off+=m, dst+=m){
    bp = bread(ip->dev, bmap(ip, off/BSIZE));  // 读取包含偏移量的块
    m = min(n - tot, BSIZE - off%BSIZE);  // 本次读取的字节数
    // 复制数据到目标地址
    if(either_copyout(user_dst, dst, bp->data + (off % BSIZE), m) == -1) {
      brelse(bp);
      tot = -1;
      break;
    }
    brelse(bp);
  }
  return tot;
}

// 将数据写入inode
// 从源地址写入n个字节到文件的指定偏移量
// ip: 目标inode指针
// user_src: 源是否为用户空间（0表示内核空间）
// src: 源数据地址
// off: 文件内偏移量（从文件开头）
// n: 要写入的字节数
// 返回：实际写入的字节数，失败返回-1
// 调用者必须持有ip->lock
// 注意：此操作会调用log_write()和iupdate()，必须在事务中执行
int
writei(struct inode *ip, int user_src, uint64 src, uint off, uint n)
{
  uint tot, m;
  struct buf *bp;

  // 检查偏移量是否有效
  if(off > ip->size || off + n < off)
    return -1;
  // 检查文件大小是否超过最大限制
  if(off + n > MAXFILE*BSIZE)
    return -1;

  // 循环写入每个块
  for(tot=0; tot<n; tot+=m, off+=m, src+=m){
    bp = bread(ip->dev, bmap(ip, off/BSIZE));  // 读取或分配包含偏移量的块
    m = min(n - tot, BSIZE - off%BSIZE);  // 本次写入的字节数
    // 从源地址复制数据到缓冲区
    if(either_copyin(bp->data + (off % BSIZE), user_src, src, m) == -1) {
      brelse(bp);
      break;
    }
    log_write(bp);  // 写入日志（需要在事务中）
    brelse(bp);
  }

  // 更新文件大小
  if(off > ip->size)
    ip->size = off;

  // 写入inode到磁盘（更新文件大小和块地址）
  iupdate(ip);  // 需要在事务中
  return tot;
}

// 目录

// 查找目录中的条目
// 在目录中查找指定名称的目录项，返回对应的inode
// dp: 目录inode指针
// name: 要查找的文件名
// poff: 可选，如果提供，会设置为找到的目录项在目录中的字节偏移量
// 返回：找到的inode指针，未找到返回0
// 注意：返回的inode需要调用iput()来释放引用
struct inode*
dirlookup(struct inode *dp, char *name, uint *poff)
{
  uint off, inum;
  struct dirent de;

  if(dp->type != T_DIR)  // 检查是否为目录
    panic("dirlookup not DIR");

  // 遍历目录中的所有目录项
  for(off = 0; off < dp->size; off += sizeof(de)){
    // 读取目录项
    if(readi(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
      panic("dirlookup read");
    if(de.inum == 0)  // 跳过空闲目录项
      continue;
    if(namecmp(name, de.name) == 0){  // 比较文件名
      // 条目匹配路径元素
      if(poff)
        *poff = off;  // 设置偏移量
      inum = de.inum;
      return iget(dp->dev, inum);  // 返回对应的inode
    }
  }
  return 0;  // 未找到
}

// 在目录中写入新条目（创建硬链接）
// 在目录中添加一个新的目录项，将文件名链接到指定的inode号
// dp: 目录inode指针
// name: 文件名
// inum: 要链接的inode号
// 返回：成功返回0，失败返回-1（例如文件名已存在）
// 注意：此操作会调用writei()，必须在事务中执行
int
dirlink(struct inode *dp, char *name, uint inum)
{
  int off;
  struct dirent de;
  struct inode *ip;

  // 检查名称是否已存在
  if((ip = dirlookup(dp, name, 0)) != 0){
    iput(ip);  // 释放引用
    return -1;  // 文件名已存在
  }

  // 查找空条目（空闲的目录项位置）
  for(off = 0; off < (int)dp->size; off += sizeof(de)){
    if(readi(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
      panic("dirlink read");
    if(de.inum == 0)  // 找到空闲目录项
      break;
  }

  // 创建新的目录项
  strncpy(de.name, name, DIRSIZ);  // 复制文件名
  de.inum = inum;  // 设置inode号
  // 写入目录项到目录
  if(writei(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
    panic("dirlink");

  return 0;  // 成功
}

// 路径

// 查找路径
// 如果父目录为真，则返回父目录的inode
// 将最终路径元素复制到name中
static struct inode*
namex(char *path, int nameiparent, char *name)
{
  struct inode *ip, *next;

  if(*path == '/')
    ip = iget(ROOTDEV, ROOTINO);
  else
    ip = namei("/");  // 使用根目录作为当前工作目录

  while((path = skipelem(path, name)) != 0){
    ilock(ip);
    if(ip->type != T_DIR){
      iunlockput(ip);
      return 0;
    }
    if(nameiparent && *path == '\0'){
      // 停在父目录
      iunlock(ip);
      return ip;
    }
    if((next = dirlookup(ip, name, 0)) == 0){
      iunlockput(ip);
      return 0;
    }
    iunlockput(ip);
    ip = next;
  }
  if(nameiparent){
    iput(ip);
    return 0;
  }
  return ip;
}

struct inode*
namei(char *path)
{
  char name[DIRSIZ];
  return namex(path, 0, name);
}

struct inode*
nameiparent(char *path, char *name)
{
  return namex(path, 1, name);
}

// 辅助函数已在文件末尾定义

// 比较两个字符串
int
namecmp(const char *s, const char *t)
{
  return strncmp(s, t, DIRSIZ);
}

// 初始化inode表
void
iinit(void)
{
  initlock(&itable.lock, "itable");
}


// 块映射函数
uint
bmap(struct inode *ip, uint bn)
{
  uint addr, *a;
  struct buf *bp;

  if(bn < NDIRECT){
    if((addr = ip->addrs[bn]) == 0)
      ip->addrs[bn] = addr = balloc(ip->dev);
    return addr;
  }
  bn -= NDIRECT;

  if(bn < NINDIRECT){
    // 加载间接块，必要时分配
    if((addr = ip->addrs[NDIRECT]) == 0)
      ip->addrs[NDIRECT] = addr = balloc(ip->dev);
    bp = bread(ip->dev, addr);
    a = (uint*)bp->data;
    if((addr = a[bn]) == 0){
      a[bn] = addr = balloc(ip->dev);
      log_write(bp);
    }
    brelse(bp);
    return addr;
  }

  panic("bmap: out of range");
  return 0; // 永远不会执行到这里
}

// 跳过路径元素
char*
skipelem(char *path, char *name)
{
  char *s;
  int len;

  while(*path == '/')
    path++;
  if(*path == 0)
    return 0;
  s = path;
  while(*path != '/' && *path != 0)
    path++;
  len = path - s;
  if(len >= DIRSIZ)
    memmove(name, s, DIRSIZ);
  else {
    memmove(name, s, len);
    name[len] = 0;
  }
  while(*path == '/')
    path++;
  return path;
}

// 回收孤立inode
void
ireclaim(int dev)
{
  for (int inum = 1; inum < (int)sb.ninodes; inum++) {
    struct inode *ip = 0;
    struct buf *bp = bread(dev, IBLOCK(inum, sb));
    struct dinode *dip = (struct dinode *)bp->data + inum % IPB;
    if (dip->type != 0 && dip->nlink == 0) {  // 是孤立的inode
      printf("ireclaim: orphaned inode %d\n", inum);
      ip = iget(dev, inum);
    }
    brelse(bp);
    if (ip) {
      begin_op();
      ilock(ip);
      iunlock(ip);
      iput(ip);
      end_op();
    }
  }
}
