#ifndef MICROPY_INCLUDED_PALMPY_CPU_SETJMP_H
#define MICROPY_INCLUDED_PALMPY_CPU_SETJMP_H

#include <stdint.h>

// Matches the freestanding setjmp/longjmp implementations in registers.S.
typedef uint32_t jmp_buf[13];
int setjmp(jmp_buf env) __attribute__((returns_twice));
void longjmp(jmp_buf env, int value) __attribute__((noreturn));

#endif
