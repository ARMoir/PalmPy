ENTRY(palmpy_start)

SECTIONS {
    . = 0;
    .text : {
        KEEP(*(.start))
        *(.text .text.* .rodata .rodata.*)
    }
    .data : { *(.data .data.* .got .got.*) }
    .bss : { *(.bss .bss.* COMMON) }
    /DISCARD/ : { *(.note* .comment) }
}

ASSERT(palmpy_start == 0, "Palm OS starts at byte zero of code #1")
ASSERT(SIZEOF(.text) <= 32768, "bootstrap exceeds 68000 PC-relative code range")
ASSERT(SIZEOF(.data) == 0 && SIZEOF(.bss) == 0, "bootstrap must have no writable globals")
