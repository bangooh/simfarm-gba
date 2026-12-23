ENTRY(_start)
SECTIONS {
 . = 0x08000000;
 .text : { KEEP(*(.boot)) *(.text*) *(.rodata*) }
 .data : { *(.data*) *(.sdata*) }
 ASSERT(SIZEOF(.data)==0,"Startup does not copy initialized RAM data")
 .bss 0x02000000 (NOLOAD) : { __zero_start = .; *(.bss*) *(COMMON) . = ALIGN(4); __zero_end = .; }
 ASSERT(SIZEOF(.bss)<=262144,"EWRAM overflow")
 .fast 0x03000000 (NOLOAD) : { __fast_start = .; *(.fast*) . = ALIGN(4); __fast_end = .; }
 ASSERT(SIZEOF(.fast)<=24576,"IWRAM overflow")
 .savecode 0x03004800 : AT(ALIGN(LOADADDR(.text)+SIZEOF(.text),4)) {
  __savecode_start = .; *(.savecode*) . = ALIGN(4); __savecode_end = .;
 }
 __savecode_src = LOADADDR(.savecode);
 __red_image = __savecode_src + (redKernel - __savecode_start);
 ASSERT(redKernelEnd-redKernel==192,"DRED06 IWRAM ABI")
 ASSERT(__fast_end<=__savecode_start,"IWRAM overlap")
 ASSERT(__savecode_end<=0x03006000,"save code touches stack")
 /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) }
}
