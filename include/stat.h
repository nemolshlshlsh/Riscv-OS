#ifndef STAT_H
#define STAT_H

#include "types.h"

// 文件统计信息结构
struct stat {
  int dev;     // 设备号
  uint ino;    // inode号
  short type;  // 文件类型
  short nlink; // 链接数
  uint64 size; // 文件大小
};

#endif
