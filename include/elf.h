#ifndef ELF_H
#define ELF_H

#include "types.h"

// ELF魔数
#define ELF_MAGIC 0x464C457FU  // "\x7FELF"

// ELF头结构
struct elfhdr {
  uint magic;  // 魔数
  uchar elf[12];
  ushort type;
  ushort machine;
  uint version;
  uint64 entry;
  uint64 phoff;
  uint64 shoff;
  uint flags;
  ushort ehsize;
  ushort phentsize;
  ushort phnum;
  ushort shentsize;
  ushort shnum;
  ushort shstrndx;
};

// 程序头结构
struct proghdr {
  uint type;
  uint flags;
  uint64 off;
  uint64 vaddr;
  uint64 paddr;
  uint64 filesz;
  uint64 memsz;
  uint64 align;
};

// 程序头类型
#define ELF_PROG_LOAD           1

// 程序头标志
#define ELF_PROG_FLAG_EXEC      1
#define ELF_PROG_FLAG_WRITE     2
#define ELF_PROG_FLAG_READ      4

#endif
