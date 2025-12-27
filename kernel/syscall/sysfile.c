// kernel/syscall/sysfile.c - 文件相关系统调用实现
#include "riscv.h"
#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "printf.h"
#include "uart.h"

// 文件描述符相关常量
#define FD_STDIN    0
#define FD_STDOUT   1
#define FD_STDERR   2
#define MAX_FD      16

// 简化的文件结构
struct file {
    int type;       // 文件类型：0=控制台，1=普通文件
    int ref;        // 引用计数
    char readable;  // 可读标志
    char writable;  // 可写标志
};

// 全局文件表（简化实现）
// static struct file console_file = {0, 1, 1, 1};  // 控制台文件（暂时未使用）

// 打开文件
int sys_open(void) {
    char path[256];
    int omode;
    
    if(argstr(0, path, sizeof(path)) < 0 || argint(1, &omode) < 0) {
        return -1;
    }
    
    // 简化实现：只支持控制台
    if(strcmp(path, "/dev/console") == 0 || strcmp(path, "/dev/stdin") == 0) {
        return FD_STDIN;
    }
    if(strcmp(path, "/dev/stdout") == 0) {
        return FD_STDOUT;
    }
    if(strcmp(path, "/dev/stderr") == 0) {
        return FD_STDERR;
    }
    
    printf("open: file %s not supported\n", path);
    return -1;
}

// 关闭文件
int sys_close(void) {
    int fd;
    
    if(argint(0, &fd) < 0)
        return -1;
    
    // 简化实现：标准文件描述符不能关闭
    if(fd < 0 || fd >= MAX_FD) {
        return -1;
    }
    
    return 0;
}

// 读文件
int sys_read(void) {
    int fd;
    int n;
    uint64 p;
    
    if(argint(0, &fd) < 0 || argaddr(1, &p) < 0 || argint(2, &n) < 0) {
        return -1;
    }
    
    // 简化实现：只支持从控制台读取
    if(fd == FD_STDIN) {
        // 从控制台读取一个字符
        char c = uart_getc();
        if(copyout(myproc()->pagetable, p, &c, 1) < 0) {
            return -1;
        }
        return 1;
    }
    
    return -1;
}

// 写文件
int sys_write(void) {
    int fd;
    uint64 p;
    int n;
    
    if(argint(0, &fd) < 0 || argaddr(1, &p) < 0 || argint(2, &n) < 0) {
        return -1;
    }
    
    // 参数有效性检查
    if(fd < 0 || fd >= MAX_FD || n < 0) {
        return -1;
    }
    
    // 限制写入大小，防止缓冲区溢出
    if(n > 1024) {
        n = 1024;
    }
    
    // 简化实现：只支持写到控制台
    if(fd == FD_STDOUT || fd == FD_STDERR) {
        char buf[1024];
        
        if(copyin(myproc()->pagetable, buf, p, n) < 0) {
            return -1;
        }
        
        // 输出到控制台
        for(int i = 0; i < n; i++) {
            uart_putc(buf[i]);
        }
        
        return n;
    }
    
    return -1;
}

// 获取文件状态（简化实现）
int sys_fstat(void) {
    int fd;
    uint64 st;
    
    if(argint(0, &fd) < 0 || argaddr(1, &st) < 0) {
        return -1;
    }
    
    // 简化实现：返回失败
    printf("fstat: not implemented\n");
    return -1;
}

// 创建目录（简化实现）
int sys_mkdir(void) {
    char path[256];
    
    if(argstr(0, path, sizeof(path)) < 0) {
        return -1;
    }
    
    printf("mkdir: %s not implemented\n", path);
    return -1;
}

// 改变当前目录（简化实现）
int sys_chdir(void) {
    char path[256];
    
    if(argstr(0, path, sizeof(path)) < 0) {
        return -1;
    }
    
    printf("chdir: %s not implemented\n", path);
    return -1;
}

// 创建硬链接（简化实现）
int sys_link(void) {
    char old[256], new[256];
    
    if(argstr(0, old, sizeof(old)) < 0 || argstr(1, new, sizeof(new)) < 0) {
        return -1;
    }
    
    printf("link: %s -> %s not implemented\n", old, new);
    return -1;
}

// 删除文件（简化实现）
int sys_unlink(void) {
    char path[256];
    
    if(argstr(0, path, sizeof(path)) < 0) {
        return -1;
    }
    
    printf("unlink: %s not implemented\n", path);
    return -1;
}

// 创建特殊文件（简化实现）
int sys_mknod(void) {
    char path[256];
    int major, minor;
    
    if(argstr(0, path, sizeof(path)) < 0 || 
       argint(1, &major) < 0 || argint(2, &minor) < 0) {
        return -1;
    }
    
    printf("mknod: %s not implemented\n", path);
    return -1;
}

// 复制文件描述符（简化实现）
int sys_dup(void) {
    int fd;
    
    if(argint(0, &fd) < 0) {
        return -1;
    }
    
    printf("dup: not implemented\n");
    return -1;
}
