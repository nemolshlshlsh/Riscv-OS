# RISC-V工具链
TOOLCHAIN_PREFIX = riscv64-unknown-elf-
CC = $(TOOLCHAIN_PREFIX)gcc
OBJDUMP = $(TOOLCHAIN_PREFIX)objdump
OBJCOPY = $(TOOLCHAIN_PREFIX)objcopy

# 编译选项
# 编译选项
CFLAGS = -march=rv64gc -mabi=lp64 -mcmodel=medany
CFLAGS += -fno-common -fno-builtin -fno-stack-protector
CFLAGS += -Wall -Wextra -Werror
CFLAGS += -ggdb -O0
CFLAGS += -Iinclude
# CFLAGS += -nostdlib  # 注释掉这行，允许使用标准库

# 链接选项
LDFLAGS = -T kernel/kernel.ld -nostdlib -nostartfiles
LDFLAGS += -Wl,--gc-sections
# 源文件
KERNEL_SOURCES = kernel/start.S kernel/main.c kernel/string.c kernel/uart.c kernel/printf.c kernel/console.c \
                 kernel/mm/kalloc.c kernel/mm/vm.c kernel/trap/trap.c kernel/trap/trampoline.S \
                 kernel/proc/proc.c kernel/proc/swtch.S \
                 kernel/syscall/syscall.c kernel/syscall/sysproc.c kernel/syscall/sysfile.c \
                 kernel/fs/bio.c kernel/fs/sleeplock.c kernel/fs/log.c kernel/fs/fs.c kernel/fs/file.c kernel/fs/dev.c kernel/fs/disk.c \
                 kernel/test_exp2.c kernel/test_exp3.c kernel/test_advanced.c kernel/test_interrupt.c kernel/test_process.c kernel/test_syscall.c kernel/test_filesystem.c kernel/test_clear_screen.c kernel/test_priority_scheduling.c kernel/test_parent_child.c
KERNEL_OBJECTS = $(KERNEL_SOURCES:.c=.o)
KERNEL_OBJECTS := $(KERNEL_OBJECTS:.S=.o)

# 目标文件
KERNEL_ELF = kernel.elf
KERNEL_BIN = kernel.bin

# 默认目标
all: $(KERNEL_ELF)

# 链接内核
$(KERNEL_ELF): $(KERNEL_OBJECTS) kernel/kernel.ld
	$(CC) $(LDFLAGS) -o $@ $(KERNEL_OBJECTS)

# 编译C文件
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# 编译汇编文件
%.o: %.S
	$(CC) $(CFLAGS) -c -o $@ $<

# 生成二进制文件
$(KERNEL_BIN): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $< $@

# 运行QEMU
qemu: $(KERNEL_ELF)
	qemu-system-riscv64 -machine virt -cpu rv64 -smp 1 -m 128M \
		-nographic -bios none -kernel $(KERNEL_ELF)

# 直接运行（默认编译并运行）
run: $(KERNEL_ELF)
	qemu-system-riscv64 -machine virt -cpu rv64 -smp 1 -m 128M \
		-nographic -bios none -kernel $(KERNEL_ELF)

# 运行测试（带输出重定向）
test: $(KERNEL_ELF)
	qemu-system-riscv64 -machine virt -cpu rv64 -smp 1 -m 128M \
		-nographic -bios none -kernel $(KERNEL_ELF) 2>&1 | tee test_output.txt

# 运行QEMU（纯净模式，不带输出重定向）
run-qemu: $(KERNEL_ELF)
	qemu-system-riscv64 -machine virt -cpu rv64 -smp 1 -m 128M \
		-nographic -bios none -kernel $(KERNEL_ELF)

# 调试模式
qemu-gdb: $(KERNEL_ELF)
	qemu-system-riscv64 -machine virt -cpu rv64 -smp 1 -m 128M \
		-nographic -bios none -kernel $(KERNEL_ELF) -s -S

# 清理
clean:
	rm -f $(KERNEL_OBJECTS) $(KERNEL_ELF) $(KERNEL_BIN)

# 反汇编
disasm: $(KERNEL_ELF)
	$(OBJDUMP) -D $< > kernel.disasm

# 实验2：printf与清屏功能
exp2: CFLAGS += -DEXP2_ONLY
exp2: clean $(KERNEL_ELF)

# 实验3：页表与内存管理
exp3: CFLAGS += -DEXP3_ONLY
exp3: clean $(KERNEL_ELF)

# 实验4：中断处理与时钟管理
exp4: CFLAGS += -DEXP4_ONLY
exp4: clean $(KERNEL_ELF)

# 实验5：进程管理与调度
exp5: CFLAGS += -DEXP5_ONLY
exp5: clean $(KERNEL_ELF)

# 实验6：系统调用
exp6: CFLAGS += -DEXP6_ONLY
exp6: clean $(KERNEL_ELF)

# 实验7：文件系统
exp7: CFLAGS += -DEXP7_ONLY
exp7: clean $(KERNEL_ELF)

# 清屏功能专用测试
clear_screen_test: CFLAGS += -DCLEAR_SCREEN_TEST_ONLY
clear_screen_test: clean $(KERNEL_ELF)

# 父进程-子进程测试
parent_child: CFLAGS += -DPARENT_CHILD_TEST_ONLY
parent_child: clean $(KERNEL_ELF)

# Advanced Experiment 3 Tests：重点展示进程调度
advanced: CFLAGS += -DADVANCED_ONLY
advanced: clean $(KERNEL_ELF)

# 别名，方便使用
q: run

# 兼容xv6的经典命令
qemu: run

# 纯净QEMU运行（用于脚本测试）
qemu-pure: run-qemu

.PHONY: all qemu qemu-gdb clean disasm test run run-qemu q qemu-pure exp2 exp3 exp4 exp5 exp6 exp7 advanced clear_screen_test parent_child
