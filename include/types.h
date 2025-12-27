#ifndef TYPES_H
#define TYPES_H

#include "stdint.h"
#include "stddef.h"

// 基本类型定义
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;

// 页表相关类型
typedef uint64_t uint64;
typedef uint32_t uint32;
typedef uint16_t uint16;
typedef uint8_t  uint8;

typedef int64_t  int64;
typedef int32_t  int32;
typedef int16_t  int16;
typedef int8_t   int8;

// 简化的类型别名
typedef uint32_t uint;

// 页表类型定义
typedef uint64_t pte_t;
typedef pte_t*   pagetable_t;

// 字符类型
typedef unsigned char uchar;

// compat typedefs used by fs structures
typedef uint16_t ushort;

#endif
