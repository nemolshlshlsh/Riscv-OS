#ifndef STDDEF_H
#define STDDEF_H

// Standard definitions for RISC-V bare metal environment
typedef unsigned long size_t;
typedef long ptrdiff_t;

#define NULL ((void*)0)
#define offsetof(type, member) ((size_t)&((type*)0)->member)

#endif
