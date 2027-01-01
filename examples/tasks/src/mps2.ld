ENTRY(kHandlers)
MEMORY {
  code (rx) : ORIGIN = 0, LENGTH = 4M
  data (rw) : ORIGIN = 0x20000000, LENGTH = 4M
}
SECTIONS {
  .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) } > code
  .data : { data_begin = .; *(.data*) . = ALIGN(4); data_end = .; } > data AT > code
  data_from = LOADADDR(.data);
  .bss (NOLOAD) : { bss_begin = .; *(.bss*) . = ALIGN(4); bss_end = .; } > data
  stack_end = ORIGIN(data) + LENGTH(data);
  /DISCARD/ : { *(.ARM.exidx*) }
}
