// 块缓存系统
//
// 块缓存是buf结构的链表，保存磁盘块内容的缓存副本。
// 在内存中缓存磁盘块减少了磁盘读取次数，并为多个进程
// 使用的磁盘块提供同步点。
//
// 接口：
// * 要获取特定磁盘块的缓冲区，调用bread
// * 修改缓冲区数据后，调用bwrite将其写入磁盘
// * 使用完缓冲区后，调用brelse
// * 调用brelse后不要使用缓冲区
// * 一次只有一个进程可以使用缓冲区，所以不要保留太久

#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "riscv.h"
#include "defs.h"
#include "fs.h"
#include "buf.h"

struct {
  struct spinlock lock;
  struct buf buf[NBUF];

  // 所有缓冲区的链表，通过prev/next连接
  // 按最近使用时间排序
  // head.next是最新的，head.prev是最旧的
  struct buf head;
} bcache;

// 初始化块缓存系统
// 初始化块缓存的锁和LRU链表
// 在系统启动时调用一次，设置所有缓冲区的初始状态
// 创建双向循环链表，head作为哨兵节点
void
binit(void)
{
  struct buf *b;

  initlock(&bcache.lock, "bcache");  // 初始化块缓存的全局锁

  // 创建缓冲区链表（双向循环链表）
  bcache.head.prev = &bcache.head;  // 初始化哨兵节点
  bcache.head.next = &bcache.head;
  // 将所有缓冲区添加到链表中
  for(b = bcache.buf; b < bcache.buf+NBUF; b++){
    b->next = bcache.head.next;  // 插入到链表头部
    b->prev = &bcache.head;
    initsleeplock(&b->lock, "buffer");  // 初始化每个缓冲区的睡眠锁
    bcache.head.next->prev = b;
    bcache.head.next = b;
  }
}

// 在缓冲区缓存中查找设备dev上的块
// 如果块已在缓存中，增加引用计数并返回
// 如果未缓存，使用LRU算法回收一个未使用的缓冲区
// dev: 设备号
// blockno: 块号
// 返回：锁定的缓冲区指针（持有睡眠锁）
// 注意：返回的缓冲区必须调用brelse()来释放
static struct buf*
bget(uint dev, uint blockno)
{
  struct buf *b;

  acquire(&bcache.lock);  // 获取块缓存锁

  // 第一遍扫描：检查块是否已经缓存
  for(b = bcache.head.next; b != &bcache.head; b = b->next){
    if(b->dev == dev && b->blockno == blockno){
      // 找到缓存的块，增加引用计数
      b->refcnt++;
      release(&bcache.lock);
      acquiresleep(&b->lock);  // 获取缓冲区的睡眠锁
      return b;
    }
  }

  // 第二遍扫描：未缓存，使用LRU算法回收缓冲区
  // 从链表尾部（最旧的）开始查找未使用的缓冲区
  for(b = bcache.head.prev; b != &bcache.head; b = b->prev){
    if(b->refcnt == 0) {  // 找到未使用的缓冲区
      // 重新分配缓冲区
      b->dev = dev;
      b->blockno = blockno;
      b->valid = 0;  // 标记为无效（需要从磁盘读取）
      b->refcnt = 1;  // 设置引用计数为1
      release(&bcache.lock);
      acquiresleep(&b->lock);  // 获取缓冲区的睡眠锁
      return b;
    }
  }
  panic("bget: no buffers");  // 所有缓冲区都在使用中
  return 0; // 永远不会执行到这里，但满足编译器要求
}

// 读取磁盘块到缓冲区
// 从设备dev读取块号blockno的内容到缓冲区
// 如果块已在缓存中且有效，直接返回
// 如果不在缓存中或无效，从磁盘读取
// dev: 设备号
// blockno: 块号
// 返回：锁定的缓冲区指针（持有睡眠锁），包含块的内容
// 注意：返回的缓冲区必须调用brelse()来释放锁和引用
struct buf*
bread(uint dev, uint blockno)
{
  struct buf *b;

  b = bget(dev, blockno);  // 获取或分配缓冲区
  if(!b->valid) {  // 如果缓冲区无效（未从磁盘读取）
    // 从磁盘读取块
    disk_rw(b, 0);  // 0表示读操作
    b->valid = 1;  // 标记为有效
  }
  return b;  // 返回锁定的缓冲区
}

// 将缓冲区内容写入磁盘
// 将缓冲区b的数据写入到磁盘的对应块
// b: 要写入的缓冲区指针
// 注意：缓冲区必须被锁定（持有睡眠锁），通常在bread()后修改数据，然后调用bwrite()
// 注意：bwrite()直接写入磁盘，不通过日志系统
//       在文件系统操作中，通常使用log_write()而不是bwrite()来确保原子性
void
bwrite(struct buf *b)
{
  // 检查锁是否被持有
  // 在初始化阶段（没有进程上下文），如果锁是锁定的，也允许写入
  struct proc *p = myproc();
  if(p == 0) {
    // 初始化阶段：只检查锁是否被锁定
    acquire(&b->lock.lk);
    if(!b->lock.locked) {
      release(&b->lock.lk);
      panic("bwrite: buffer not locked");
    }
    release(&b->lock.lk);
  } else {
    // 正常阶段：检查当前进程是否持有锁
    if(!holdingsleep(&b->lock))
      panic("bwrite");
  }
  
  // 写入磁盘
  disk_rw(b, 1);  // 1表示写操作
}

// 释放锁定的缓冲区
// 释放缓冲区的睡眠锁，减少引用计数
// 如果引用计数为0，将缓冲区移到LRU链表头部（标记为最近使用）
// b: 要释放的缓冲区指针
// 注意：调用brelse()后不要再使用缓冲区
// 注意：必须与bread()或bget()配对使用
void
brelse(struct buf *b)
{
  // 检查锁是否被持有
  // 在初始化阶段（没有进程上下文），如果锁是锁定的，也允许释放
  struct proc *p = myproc();
  if(p == 0) {
    // 初始化阶段：只检查锁是否被锁定
    acquire(&b->lock.lk);
    if(!b->lock.locked) {
      release(&b->lock.lk);
      panic("brelse: buffer not locked");
    }
    release(&b->lock.lk);
  } else {
    // 正常阶段：检查当前进程是否持有锁
    if(!holdingsleep(&b->lock))
      panic("brelse");
  }

  releasesleep(&b->lock);  // 释放缓冲区的睡眠锁

  acquire(&bcache.lock);  // 获取块缓存锁
  b->refcnt--;  // 减少引用计数
  if (b->refcnt == 0) {
    // 引用计数为0，没有人在使用它
    // 将缓冲区移到LRU链表头部（标记为最近使用）
    b->next->prev = b->prev;
    b->prev->next = b->next;  // 从当前位置移除
    b->next = bcache.head.next;
    b->prev = &bcache.head;  // 插入到链表头部
    bcache.head.next->prev = b;
    bcache.head.next = b;
  }
  
  release(&bcache.lock);  // 释放块缓存锁
}

// 固定缓冲区（增加引用计数）
// 防止缓冲区被LRU算法回收
// 用于日志系统，确保日志块在提交前不会被回收
// b: 要固定的缓冲区指针
// 注意：调用bpin()后必须调用bunpin()来取消固定
void
bpin(struct buf *b) {
  acquire(&bcache.lock);  // 获取块缓存锁
  b->refcnt++;  // 增加引用计数（防止被回收）
  release(&bcache.lock);  // 释放块缓存锁
}

// 取消固定缓冲区（减少引用计数）
// 与bpin()配对使用，取消对缓冲区的固定
// b: 要取消固定的缓冲区指针
// 注意：必须与bpin()配对使用
void
bunpin(struct buf *b) {
  acquire(&bcache.lock);  // 获取块缓存锁
  b->refcnt--;  // 减少引用计数
  release(&bcache.lock);  // 释放块缓存锁
}
