ENTRY(_start)
SECTIONS {
  . = 0x80000000;
  .text : { *(.text.first) *(.text*) *(.rodata*) *(.srodata*) }
  .data : { *(.data*) *(.sdata*) }
  .bss (NOLOAD) : { . = ALIGN(8); bss_begin = .; *(.bss*) *(.sbss*) . = ALIGN(8); bss_end = .; }
  . = ALIGN(16) + 2K;
  stack_end = .;
}
