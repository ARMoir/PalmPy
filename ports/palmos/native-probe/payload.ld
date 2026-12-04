ENTRY(probe_entry)

/* Every bank can live at a different Palm OS address. High words identify
 * banks in link-time addresses; low words are offsets within those banks. */
SECTIONS {
    .payload0 0x00000 : {
        *(.text.probe_entry)
        *compile.o(.text .text.*)
        *emitbc.o(.text .text.*)
        *emitcommon.o(.text .text.*)
        *lexer.o(.text .text.*)
        *parse.o(.text .text.*)
        *modjson.o(.text .text.*)
        *modre.o(.text .text.*)
        *modhashlib.o(.text .text.*)
        *modrandom.o(.text .text.*)
        *stream.o(.text .text.*)
        *objstringio.o(.text .text.*)
        *modstruct.o(.text .text.*)
        *objarray.o(.text .text.*)
        *objslice.o(.text .text.*)
        *objnamedtuple.o(.text .text.*)
        *modcollections.o(.text .text.*)
        *modio.o(.text .text.*)
        *modclock.o(.text .text.*)
        *modcurses.o(.text .text.*)
        *builtinimport.o(.text .text.*)
        *frozenmod.o(.text .text.*)
        *modbuiltins.o(.text .text.*)
    }
    payload0_data_end = .;
    payload0_memory_end = .;

    /* Capture numeric code before the catch-all core text bank. */
    . = 0x40000;
    .payload4 : {
        *objfloat.o(.text .text.*)
        *objcomplex.o(.text .text.*)
        *objint_mpz.o(.text .text.*)
        *mpz.o(.text .text.*)
        *modmath.o(.text .text.*)
        *modcmath.o(.text .text.*)
        *formatfloat.o(.text .text.*)
        *parsenum.o(.text .text.*)
        *binary.o(.text .text.*)
        *numeric_libc.o(.text .text.*)
        *softfloat/*.o(.text .text.*)
    }
    payload4_data_end = .;
    payload4_memory_end = .;

    . = 0x50000;
    .payload5 : { *libm_dbl/*.o(.text .text.*) }
    payload5_data_end = .;
    payload5_memory_end = .;

    . = 0x10000;
    .payload1 : { *(.text .text.*) }
    payload1_data_end = .;
    payload1_memory_end = .;

    . = 0x20000;
    .payload2 : {
        *(.rodata .rodata.*)
        *(.data .data.*)
    }
    payload2_data_end = .;
    payload2_memory_end = .;

    . = 0x30000;
    payload3_data_end = .;
    .payload3_bss (NOLOAD) : { *(.bss .bss.* COMMON) }
    payload3_memory_end = .;

    /DISCARD/ : { *(.note* .comment .eh_frame*) }
}
