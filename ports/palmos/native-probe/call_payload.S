    .text
    .globl palmpy_call_payload
    .type palmpy_call_payload, @function
palmpy_call_payload:
    /* A2 holds the Palm stack while the payload runs on its private stack. */
    move.l %a2, -(%sp)
    move.l %sp, %a2
    move.l 20(%a2), %sp
    move.l %sp, -(%sp)
    move.l 16(%a2), -(%sp)
    move.l 12(%a2), -(%sp)
    move.l 8(%a2), %a0
    jsr (%a0)
    move.l %a2, %sp
    move.l (%sp)+, %a2
    rts
    .size palmpy_call_payload, .-palmpy_call_payload
