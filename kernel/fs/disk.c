// 简化的内存模拟磁盘驱动
// 使用内存数组模拟磁盘存储，用于文件系统测试

#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "fs.h"
#include "buf.h"
#include "spinlock.h"

// 内存模拟磁盘存储
// 使用静态数组模拟磁盘，大小为FSSIZE个块
static uchar disk_storage[FSSIZE][BSIZE];
static struct spinlock disk_lock;

// 磁盘I/O统计
static uint64 disk_read_count = 0;
static uint64 disk_write_count = 0;

// 初始化磁盘驱动
void
disk_init(void)
{
  initlock(&disk_lock, "disk");
  
  // 初始化磁盘存储为零
  memset(disk_storage, 0, sizeof(disk_storage));
  
  // 初始化超级块（块1）
  struct superblock sb;
  sb.magic = FSMAGIC;
  sb.size = FSSIZE;
  sb.nblocks = FSSIZE - 1;  // 减去超级块本身
  sb.ninodes = 200;
  sb.nlog = 30;
  sb.logstart = 2;
  sb.inodestart = 2 + sb.nlog;
  sb.bmapstart = sb.inodestart + sb.ninodes / IPB;
  
  // 将超级块写入磁盘（块1）
  memmove(disk_storage[1], &sb, sizeof(sb));
  
  printf("Disk driver initialized: %d blocks, %d bytes per block\n", 
         FSSIZE, BSIZE);
}

// 从磁盘读取一个块
// write = 0 表示读操作
void
disk_rw(struct buf *b, int write)
{
  if(b == 0)
    panic("disk_rw: null buffer");
  
  if(b->blockno >= FSSIZE)
    panic("disk_rw: blockno out of range");
  
  acquire(&disk_lock);
  
  if(write == 0) {
    // 读操作：从模拟磁盘复制到缓冲区
    memmove(b->data, disk_storage[b->blockno], BSIZE);
    disk_read_count++;
  } else {
    // 写操作：从缓冲区复制到模拟磁盘
    memmove(disk_storage[b->blockno], b->data, BSIZE);
    disk_write_count++;
    b->disk = 1;  // 标记为已写入磁盘
  }
  
  release(&disk_lock);
}

// 获取磁盘I/O统计信息
void
disk_get_stats(uint64 *reads, uint64 *writes)
{
  acquire(&disk_lock);
  if(reads)
    *reads = disk_read_count;
  if(writes)
    *writes = disk_write_count;
  release(&disk_lock);
}

// 重置磁盘I/O统计
void
disk_reset_stats(void)
{
  acquire(&disk_lock);
  disk_read_count = 0;
  disk_write_count = 0;
  release(&disk_lock);
}

// 验证磁盘块内容（用于调试）
int
disk_verify_block(uint blockno, uchar *expected_data)
{
  if(blockno >= FSSIZE)
    return -1;
  
  acquire(&disk_lock);
  int result = memcmp((void*)disk_storage[blockno], (void*)expected_data, BSIZE);
  release(&disk_lock);
  
  return result == 0 ? 0 : -1;
}

// 打印磁盘块内容（用于调试）
void
disk_print_block(uint blockno, int bytes)
{
  if(blockno >= FSSIZE) {
    printf("disk_print_block: blockno %d out of range\n", blockno);
    return;
  }
  
  if(bytes > BSIZE)
    bytes = BSIZE;
  
  acquire(&disk_lock);
  printf("Block %d contents (first %d bytes):\n", blockno, bytes);
  for(int i = 0; i < bytes; i++) {
    if(i % 16 == 0)
      printf("%04x: ", i);
    printf("%02x ", disk_storage[blockno][i]);
    if((i + 1) % 16 == 0)
      printf("\n");
  }
  if(bytes % 16 != 0)
    printf("\n");
  release(&disk_lock);
}
