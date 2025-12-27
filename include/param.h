#ifndef PARAM_H
#define PARAM_H

// 系统参数定义
#define NPROC         64    // 最大进程数
#define NCPU          8     // 最大CPU数
#define NOFILE        16    // 每个进程最大打开文件数
#define NFILE         100   // 系统最大打开文件数
#define NINODE        50    // 最大inode数
#define NDEV          10    // 最大设备数
#define ROOTDEV       1     // 根设备号
#define MAXARG        32    // 最大参数数
#define MAXOPBLOCKS   10    // 最大操作块数
#define LOGSIZE       (MAXOPBLOCKS*3)  // 日志大小
#define NBUF          (MAXOPBLOCKS*3)  // 缓冲区大小
#define FSSIZE        1000  // 文件系统大小

// 内存管理参数
#define KSTACKSIZE    4096  // 内核栈大小
#define USERTOP       0x40000000L  // 用户空间顶部

#endif
