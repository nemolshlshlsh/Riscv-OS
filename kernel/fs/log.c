// 简单的日志系统，允许并发的文件系统调用
//
// 日志事务包含多个文件系统调用的更新。
// 日志系统只在没有文件系统调用活动时才提交。
// 因此永远不需要推理提交是否会将未提交的系统调用更新写入磁盘。
//
// 系统调用应该调用begin_op()/end_op()来标记其开始和结束。
// 通常begin_op()只是增加正在进行的文件系统调用计数并返回。
// 但如果它认为日志即将用完，它会睡眠直到最后一个未完成的end_op()提交。
//
// 日志是包含磁盘块的物理重做日志。
// 磁盘日志格式：
//   头块，包含块A、B、C等的块号
//   块A
//   块B
//   块C
//   ...
// 日志追加是同步的。

#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "buf.h"

// 头块的内容，用于磁盘头块和在内存中跟踪提交前记录的块号
struct logheader {
  int n;
  int block[LOGSIZE];
};

struct log {
  struct spinlock lock;
  int start;
  int outstanding; // 有多少文件系统调用正在执行
  int committing;  // 在commit()中，请等待
  int dev;
  struct logheader lh;
};
struct log log;

static void recover_from_log(void);
static void commit();

void
initlog(int dev, struct superblock *sb)
{
  if (sizeof(struct logheader) >= BSIZE)
    panic("initlog: too big logheader");

  initlock(&log.lock, "log");
  log.start = sb->logstart;
  log.dev = dev;
  recover_from_log();
}

// 将已提交的块从日志复制到其主位置
static void
install_trans(int recovering)
{
  int tail;

  for (tail = 0; tail < log.lh.n; tail++) {
    if(recovering) {
      printf("recovering tail %d dst %d\n", tail, log.lh.block[tail]);
    }
    struct buf *lbuf = bread(log.dev, log.start+tail+1); // 读取日志块
    struct buf *dbuf = bread(log.dev, log.lh.block[tail]); // 读取目标
    memmove(dbuf->data, lbuf->data, BSIZE);  // 将块复制到目标
    bwrite(dbuf);  // 将目标写入磁盘
    if(recovering == 0)
      bunpin(dbuf);
    brelse(lbuf);
    brelse(dbuf);
  }
}

// 从磁盘读取日志头到内存日志头
static void
read_head(void)
{
  struct buf *buf = bread(log.dev, log.start);
  struct logheader *lh = (struct logheader *) (buf->data);
  int i;
  log.lh.n = lh->n;
  for (i = 0; i < log.lh.n; i++) {
    log.lh.block[i] = lh->block[i];
  }
  brelse(buf);
}

// 将内存日志头写入磁盘
// 这是当前事务提交的真正点
static void
write_head(void)
{
  struct buf *buf = bread(log.dev, log.start);
  struct logheader *hb = (struct logheader *) (buf->data);
  int i;
  hb->n = log.lh.n;
  for (i = 0; i < log.lh.n; i++) {
    hb->block[i] = log.lh.block[i];
  }
  bwrite(buf);
  brelse(buf);
}

static void
recover_from_log(void)
{
  read_head();
  install_trans(1); // 如果已提交，从日志复制到磁盘
  log.lh.n = 0;
  write_head(); // 清除日志
}

// 在每个文件系统调用开始时调用
void
begin_op(void)
{
  acquire(&log.lock);
  while(1){
    if(log.committing){
      sleep(&log, &log.lock);
    } else if(log.lh.n + (log.outstanding+1)*MAXOPBLOCKS > LOGSIZE){
      // 此操作可能耗尽日志空间；等待提交
      sleep(&log, &log.lock);
    } else {
      log.outstanding += 1;
      release(&log.lock);
      break;
    }
  }
}

// 在每个文件系统调用结束时调用
// 如果这是最后一个未完成的操作，则提交
void
end_op(void)
{
  int do_commit = 0;

  acquire(&log.lock);
  log.outstanding -= 1;
  if(log.committing)
    panic("log.committing");
  if(log.outstanding == 0){
    do_commit = 1;
    log.committing = 1;
  } else {
    // begin_op()可能正在等待日志空间，
    // 减少log.outstanding已减少保留空间量
    wakeup(&log);
  }
  release(&log.lock);

  if(do_commit){
    // 调用commit而不持有锁，因为不允许在持有锁时睡眠
    commit();
    acquire(&log.lock);
    log.committing = 0;
    wakeup(&log);
    release(&log.lock);
  }
}

// 将修改的块从缓存复制到日志
static void
write_log(void)
{
  int tail;

  for (tail = 0; tail < log.lh.n; tail++) {
    struct buf *to = bread(log.dev, log.start+tail+1); // 日志块
    struct buf *from = bread(log.dev, log.lh.block[tail]); // 缓存块
    memmove(to->data, from->data, BSIZE);
    bwrite(to);  // 写入日志
    brelse(from);
    brelse(to);
  }
}

static void
commit()
{
  if (log.lh.n > 0) {
    write_log();     // 将修改的块从缓存写入日志
    write_head();    // 将头写入磁盘 -- 真正的提交
    install_trans(0); // 现在将写入安装到主位置
    log.lh.n = 0;
    write_head();    // 从日志中擦除事务
  }
}

// 调用者已修改b->data并完成缓冲区
// 记录块号并通过增加refcnt在缓存中固定
// commit()/write_log()将执行磁盘写入
//
// log_write()替换bwrite()；典型用法是：
//   bp = bread(...)
//   modify bp->data[]
//   log_write(bp)
//   brelse(bp)
void
log_write(struct buf *b)
{
  int i;

  acquire(&log.lock);
  if (log.lh.n >= LOGSIZE)
    panic("too big a transaction");
  if (log.outstanding < 1)
    panic("log_write outside of trans");

  for (i = 0; i < log.lh.n; i++) {
    if (log.lh.block[i] == (int)b->blockno)   // 日志吸收
      break;
  }
  log.lh.block[i] = (int)b->blockno;
  if (i == log.lh.n) {  // 向日志添加新块？
    bpin(b);
    log.lh.n++;
  }
  release(&log.lock);
}

// 打印日志内容（用于调试）
void
print_log(void)
{
  acquire(&log.lock);
  
  printf("=== Log Information ===\n");
  printf("Log start block: %d\n", log.start);
  printf("Log size: %d blocks\n", LOGSIZE);
  printf("Outstanding operations: %d\n", log.outstanding);
  printf("Committing: %d\n", log.committing);
  printf("Current log entries (in memory): %d\n", log.lh.n);
  
  // 从磁盘读取日志头
  release(&log.lock);
  struct buf *head_buf = bread(log.dev, log.start);
  struct logheader *lh = (struct logheader *) (head_buf->data);
  int disk_log_n = lh->n;
  
  printf("Disk log header entries: %d\n", disk_log_n);
  
  if(disk_log_n > 0) {
    printf("\nLogged block numbers:\n");
    int i;
    for(i = 0; i < disk_log_n && i < LOGSIZE; i++) {
      printf("  [%d] Block %d", i, lh->block[i]);
      
      // 读取并显示日志数据块的前32字节
      struct buf *lbuf = bread(log.dev, log.start + i + 1);
      if(lbuf) {
        printf(" - Data (first 32 bytes): ");
        int j;
        for(j = 0; j < 32 && j < BSIZE; j++) {
          printf("%02x ", lbuf->data[j]);
        }
        // 如果是文本数据，也显示ASCII字符
        printf(" | ASCII: ");
        for(j = 0; j < 32 && j < BSIZE; j++) {
          char c = lbuf->data[j];
          if(c >= 32 && c < 127) {
            printf("%c", c);
          } else {
            printf(".");
          }
        }
        printf("\n");
        brelse(lbuf);
      } else {
        printf(" (failed to read)\n");
      }
    }
  } else {
    printf("Log is empty (no pending transactions on disk)\n");
  }
  
  brelse(head_buf);
  printf("=== End Log Information ===\n");
}

// 导出日志内容到文本格式（用于保存到文件）
void
export_log_to_text(void)
{
  acquire(&log.lock);
  
  printf("\n");
  printf("========================================\n");
  printf("FILE SYSTEM LOG EXPORT\n");
  printf("========================================\n");
  printf("Export Time: (kernel time)\n");
  printf("Log Configuration:\n");
  printf("  Start Block: %d\n", log.start);
  printf("  Log Size: %d blocks\n", LOGSIZE);
  printf("  Outstanding Operations: %d\n", log.outstanding);
  printf("  Committing: %d\n", log.committing);
  printf("  Current Entries (in memory): %d\n", log.lh.n);
  printf("\n");
  
  // 从磁盘读取日志头
  release(&log.lock);
  struct buf *head_buf = bread(log.dev, log.start);
  struct logheader *lh = (struct logheader *) (head_buf->data);
  int disk_log_n = lh->n;
  
  printf("Disk Log Status:\n");
  printf("  Disk Log Entries: %d\n", disk_log_n);
  printf("\n");
  
  if(disk_log_n > 0) {
    printf("Logged Blocks:\n");
    printf("----------------------------------------\n");
    int i;
    for(i = 0; i < disk_log_n && i < LOGSIZE; i++) {
      printf("Entry %d:\n", i);
      printf("  Block Number: %d\n", lh->block[i]);
      printf("  Log Block Address: %d (log.start + %d + 1)\n", log.start + i + 1, i);
      
      // 读取日志数据块
      struct buf *lbuf = bread(log.dev, log.start + i + 1);
      if(lbuf) {
        printf("  Data Size: %d bytes\n", BSIZE);
        printf("  Hex Dump (first 128 bytes):\n");
        int j;
        for(j = 0; j < 128 && j < BSIZE; j++) {
          if(j % 16 == 0) {
            printf("    %04x: ", j);
          }
          printf("%02x ", lbuf->data[j]);
          if((j + 1) % 16 == 0) {
            printf(" | ");
            int k;
            for(k = j - 15; k <= j; k++) {
              char c = lbuf->data[k];
              if(c >= 32 && c < 127) {
                printf("%c", c);
              } else {
                printf(".");
              }
            }
            printf("\n");
          }
        }
        if(j % 16 != 0) {
          // 补齐最后一行
          int padding = 16 - (j % 16);
          int k;
          for(k = 0; k < padding; k++) {
            printf("   ");
          }
          printf(" | ");
          int start = (j / 16) * 16;
          for(k = start; k < j; k++) {
            char c = lbuf->data[k];
            if(c >= 32 && c < 127) {
              printf("%c", c);
            } else {
              printf(".");
            }
          }
          printf("\n");
        }
        printf("\n");
        brelse(lbuf);
      } else {
        printf("  ERROR: Failed to read log block\n");
        printf("\n");
      }
    }
    printf("----------------------------------------\n");
  } else {
    printf("Log Status: Empty (no pending transactions)\n");
    printf("\n");
  }
  
  brelse(head_buf);
  printf("========================================\n");
  printf("END OF LOG EXPORT\n");
  printf("========================================\n");
  printf("\n");
}