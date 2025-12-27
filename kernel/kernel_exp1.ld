/* kernel/kernel_exp1.ld - 实验1专用链接脚本 */

OUTPUT_ARCH( "riscv" )
ENTRY( _start )

SECTIONS
{
  /* 代码段从0x80000000开始 */
  . = 0x80000000;
  
  /* 代码段 */
  .text : {
    *(.text .text.*)
    . = ALIGN(0x1000);
  }
  
  /* 只读数据段 */
  .rodata : {
    *(.rodata .rodata.*)
    . = ALIGN(0x1000);
  }
  
  /* 数据段 */
  .data : {
    *(.data .data.*)
    . = ALIGN(0x1000);
  }
  
  /* BSS段 */
  .bss : {
    __bss_start = .;
    *(.bss .bss.*)
    *(COMMON)
    __bss_end = .;
    . = ALIGN(0x1000);
  }
  
  /* 内核结束地址 */
  _end = .;
  
  /* 丢弃其他段 */
  /DISCARD/ : {
    *(.comment)
    *(.note*)
  }
}
