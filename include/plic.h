#ifndef PLIC_H
#define PLIC_H

#include "types.h"
#include "memlayout.h"

// PLIC函数声明
void plicinit(void);
void plicinithart(void);
int plic_claim(void);
void plic_complete(int irq);

#endif
