// user/hello.c - 简单的用户态程序示例
#include "user.h"

int main(int argc, char *argv[]) {
    printf("Hello, World from user space!\n");
    printf("My PID is: %d\n", getpid());
    
    // 测试系统调用
    int pid = fork();
    if(pid == 0) {
        // 子进程
        printf("Child process: PID=%d\n", getpid());
        exit(0);
    } else if(pid > 0) {
        // 父进程
        printf("Parent process: created child PID=%d\n", pid);
        int status;
        wait(&status);
        printf("Child exited with status: %d\n", status);
    } else {
        printf("Fork failed!\n");
    }
    
    exit(0);
}
