// 设备管理

#include "types.h"
#include "defs.h"
#include "param.h"
#include "fs.h"
#include "file.h"
#include "spinlock.h"
#include "fcntl.h"

// 设备表已在defs.h中声明

// 控制台设备
int console_read(int user_dst, uint64 dst, int n) {
  (void)user_dst;  // 暂时未使用
  (void)dst;       // 暂时未使用
  (void)n;         // 暂时未使用
  // 暂时返回0，等实现控制台读取
  return 0;
}

int console_write(int user_src, uint64 src, int n) {
  (void)user_src;  // 暂时未使用
  (void)src;       // 暂时未使用
  (void)n;         // 暂时未使用
  // 暂时返回0，等实现控制台写入
  return 0;
}

void devinit(void) {
  // 初始化控制台设备
  devsw[CONSOLE].read = console_read;
  devsw[CONSOLE].write = console_write;
}
