/* The file of a kernel of a machine with x86-64 processors, as a loader of Linux takes it (the
 * 64-bit boot protocol): a page that says what it is, then the kernel as it lies in memory. It is
 * put at 2 MiB, and runs at the top of the addresses, where the processor's page tables lead there. */
ENTRY(okal_entry)
OUTPUT_FORMAT("elf64-x86-64")
OKAL_AT = 0x200000;
OKAL_TOP = 0xffffffff80000000;
SECTIONS {
    . = OKAL_AT - 0x1000;
    .header : { KEEP(*(.okal.header)) . = ALIGN(0x1000); }
    __okal_begin = OKAL_AT;
    .start : { KEEP(*(.okal.start)) }

    . += OKAL_TOP;
    .text : AT(ADDR(.text) - OKAL_TOP) { *(.text .text.*) }
    .rodata : AT(ADDR(.rodata) - OKAL_TOP) { *(.rodata .rodata.*) *(.lrodata .lrodata.*) }
    .eh_frame : AT(ADDR(.eh_frame) - OKAL_TOP) { __eh_frame_start = .; KEEP(*(.eh_frame)) __eh_frame_end = .; }
    .eh_frame_hdr : AT(ADDR(.eh_frame_hdr) - OKAL_TOP) { KEEP(*(.eh_frame_hdr)) }
    __eh_frame_hdr_start = SIZEOF(.eh_frame_hdr) > 0 ? ADDR(.eh_frame_hdr) : 0;
    __eh_frame_hdr_end   = SIZEOF(.eh_frame_hdr) > 0 ? . : 0;
    .gcc_except_table : AT(ADDR(.gcc_except_table) - OKAL_TOP) { *(.gcc_except_table .gcc_except_table.*) }

    . = ALIGN(0x1000);
    __okal_written = .;
    .tdata : AT(ADDR(.tdata) - OKAL_TOP) { __tls_start = .; *(.tdata .tdata.*) }
    .tbss : AT(ADDR(.tbss) - OKAL_TOP) { *(.tbss .tbss.*) *(.tcommon) }
    __tls_filesz = SIZEOF(.tdata);
    __tls_memsz = SIZEOF(.tdata) + SIZEOF(.tbss);
    .preinit_array : AT(ADDR(.preinit_array) - OKAL_TOP) { PROVIDE_HIDDEN(__preinit_array_start = .); KEEP(*(.preinit_array)) PROVIDE_HIDDEN(__preinit_array_end = .); }
    .init_array : AT(ADDR(.init_array) - OKAL_TOP) {
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*))) KEEP(*(.init_array))
        PROVIDE_HIDDEN(__init_array_end = .);
    }
    .fini_array : AT(ADDR(.fini_array) - OKAL_TOP) {
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT_BY_INIT_PRIORITY(.fini_array.*))) KEEP(*(.fini_array))
        PROVIDE_HIDDEN(__fini_array_end = .);
    }
    .data : AT(ADDR(.data) - OKAL_TOP) { *(.data .data.*) *(.ldata .ldata.*) *(.got .got.plt) }
    . = ALIGN(0x1000);
    __okal_filed = . - OKAL_TOP;
    .bss : AT(ADDR(.bss) - OKAL_TOP) { __bss_start = .; *(.bss .bss.*) *(.lbss .lbss.*) *(COMMON) . = ALIGN(0x1000); __bss_end = .; }
    __okal_end = . - OKAL_TOP;
    __okal_size = __okal_end - OKAL_AT;
    /* Where the first instructions reach these, before the tables lead to the top. */
    okal_bss_at = __bss_start - OKAL_TOP;
    okal_bss_end_at = __bss_end - OKAL_TOP;
    okal_tables_at = okal_tables - OKAL_TOP;
    /DISCARD/ : { *(.comment) *(.note .note.*) }
}
