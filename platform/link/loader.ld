/* The file of a program that the kernel puts into memory as it is (`Flat' in apps/kernel): what is
 * run and read, then what is written to, each from a page on. */
ENTRY(okal_begin)
OKAL_BASE = 0x1000000;
SECTIONS {
    . = OKAL_BASE;
    .header : {
        BYTE(0x6f) BYTE(0x6b) BYTE(0x61) BYTE(0x6c) BYTE(0x66) BYTE(0x6c) BYTE(0x61) BYTE(0x74)
        QUAD(OKAL_BASE) QUAD(okal_writable) QUAD(okal_filed) QUAD(okal_ends) QUAD(okal_begin)
        QUAD(okal_table)
    }
    .text : { *(.text .text.*) }
    .rodata : { *(.rodata .rodata.*) *(.lrodata .lrodata.*) }
    .eh_frame : { __eh_frame_start = .; KEEP(*(.eh_frame)) __eh_frame_end = .; }
    .eh_frame_hdr : { KEEP(*(.eh_frame_hdr)) }
    __eh_frame_hdr_start = SIZEOF(.eh_frame_hdr) > 0 ? ADDR(.eh_frame_hdr) : 0;
    __eh_frame_hdr_end   = SIZEOF(.eh_frame_hdr) > 0 ? . : 0;
    .gcc_except_table : { *(.gcc_except_table .gcc_except_table.*) }

    . = ALIGN(0x1000);
    okal_writable = .;
    .tdata : { __tls_start = .; *(.tdata .tdata.*) }
    .tbss : { *(.tbss .tbss.*) *(.tcommon) }
    .preinit_array : { PROVIDE_HIDDEN(__preinit_array_start = .); KEEP(*(.preinit_array)) PROVIDE_HIDDEN(__preinit_array_end = .); }
    .init_array : {
        PROVIDE_HIDDEN(__init_array_start = .);
        KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*))) KEEP(*(.init_array))
        PROVIDE_HIDDEN(__init_array_end = .);
    }
    .fini_array : {
        PROVIDE_HIDDEN(__fini_array_start = .);
        KEEP(*(SORT_BY_INIT_PRIORITY(.fini_array.*))) KEEP(*(.fini_array))
        PROVIDE_HIDDEN(__fini_array_end = .);
    }
    .data : { *(.data .data.*) *(.ldata .ldata.*) *(.got .got.plt) . = ALIGN(8); okal_table = .; QUAD(0) }
    okal_filed = .;
    .bss : { __bss_start = .; *(.bss .bss.*) *(.lbss .lbss.*) *(COMMON) . = ALIGN(0x1000); __bss_end = .; }
    okal_ends = .;
    /DISCARD/ : { *(.comment) *(.note .note.*) }
}
