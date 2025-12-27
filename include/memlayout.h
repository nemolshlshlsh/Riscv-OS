#ifndef MEMLAYOUT_H
#define MEMLAYOUT_H

#include "types.h"
#include "riscv.h"

// 物理内存布局
// qemu -machine virt 设置如下，基于qemu的hw/riscv/virt.c:
//
// 00001000 -- boot ROM, provided by qemu
// 02000000 -- CLINT
// 0C000000 -- PLIC
// 10000000 -- uart0 
// 10001000 -- virtio disk 
// 80000000 -- qemu的boot ROM加载内核到这里，然后跳转到这里
// unused RAM after 80000000

// 内核使用物理内存如下:
// 80000000 -- entry.S, 然后内核文本和数据
// end -- 内核页分配区域开始
// PHYSTOP -- 内核使用的RAM结束

// qemu将UART寄存器放在物理内存的这个位置
#define UART0 0x10000000L
#define UART0_IRQ 10

// virtio mmio接口
#define VIRTIO0 0x10001000
#define VIRTIO0_IRQ 1

// qemu将平台级中断控制器(PLIC)放在这里
#define PLIC 0x0c000000L
#define PLIC_PRIORITY (PLIC + 0x0)
#define PLIC_PENDING (PLIC + 0x1000)
#define PLIC_SENABLE(hart) (PLIC + 0x2080 + (hart)*0x100)
#define PLIC_SPRIORITY(hart) (PLIC + 0x201000 + (hart)*0x2000)
#define PLIC_SCLAIM(hart) (PLIC + 0x201004 + (hart)*0x2000)

// 内核期望有RAM
// 供内核和用户页使用
// 从物理地址0x80000000到PHYSTOP
#define KERNBASE 0x80000000L
#define PHYSTOP (KERNBASE + 128*1024*1024)

// 将trampoline页映射到最高地址
// 在用户和内核空间中
#define TRAMPOLINE (MAXVA - PGSIZE)

// 将内核栈映射到trampoline下方
// 每个都被无效的守护页包围
#define KSTACK(p) (TRAMPOLINE - ((p)+1)* 2*PGSIZE)

// 用户内存布局
// 地址零首先:
//   text
//   original data and bss
//   fixed-size stack
//   expandable heap
//   ...
//   TRAPFRAME (p->trapframe, used by the trampoline)
//   TRAMPOLINE (与内核中相同的页)
#define TRAPFRAME (TRAMPOLINE - PGSIZE)

#endif
