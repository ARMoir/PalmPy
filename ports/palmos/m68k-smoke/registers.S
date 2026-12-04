    .text

    .globl gc_collect
    .type gc_collect, @function
gc_collect:
    /* Save the caller's data and address registers before entering C. */
    movem.l %d0-%d7/%a0-%a7, -(%sp)
    move.l %sp, %a0
    move.l %a0, -(%sp)
    jsr palmpy_scan_gc_roots
    lea 68(%sp), %sp
    rts
    .size gc_collect, .-gc_collect

    .globl setjmp
    .type setjmp, @function
setjmp:
    movea.l 4(%sp), %a0
    movem.l %d2-%d7/%a2-%a7, (%a0)
    move.l (%sp), 48(%a0)
    moveq #0, %d0
    rts
    .size setjmp, .-setjmp

    .globl longjmp
    .type longjmp, @function
longjmp:
    movea.l 4(%sp), %a0
    move.l 8(%sp), %d0
    bne.s 1f
    moveq #1, %d0
1:
    movea.l 48(%a0), %a1
    movem.l (%a0), %d2-%d7/%a2-%a7
    addq.l #4, %sp
    jmp (%a1)
    .size longjmp, .-longjmp

    .section .note.GNU-stack,"",@progbits
