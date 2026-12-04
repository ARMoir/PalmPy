    .text

    .globl _start
    .type _start, @function
_start:
    move.l %sp, %a0
    move.l %a0, -(%sp)
    jsr palmpy_smoke_main
    move.l %d0, -(%sp)
    jsr palmpy_linux_exit
    .size _start, .-_start

    .globl palmpy_linux_exit
    .type palmpy_linux_exit, @function
palmpy_linux_exit:
    move.l 4(%sp), %d1
    moveq #1, %d0               /* Linux __NR_exit */
    trap #0
    illegal
    .size palmpy_linux_exit, .-palmpy_linux_exit

    .globl palmpy_linux_write
    .type palmpy_linux_write, @function
palmpy_linux_write:
    movem.l %d2-%d3, -(%sp)
    move.l 12(%sp), %d2
    move.l 16(%sp), %d3
    moveq #1, %d1               /* stdout */
    moveq #4, %d0               /* Linux __NR_write */
    trap #0
    movem.l (%sp)+, %d2-%d3
    rts
    .size palmpy_linux_write, .-palmpy_linux_write

    .section .note.GNU-stack,"",@progbits
