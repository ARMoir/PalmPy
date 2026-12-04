#ifndef MICROPY_INCLUDED_PALMPY_SMOKE_H
#define MICROPY_INCLUDED_PALMPY_SMOKE_H

#include <stddef.h>

#define PALMPY_SMOKE_HEAP_SIZE (32U * 1024U)

// The caller supplies the heap and bounds of the active descending C stack.
int palmpy_run_smoke(void *stack_top, size_t stack_size, void *heap);
int palmpy_run_source(void *stack_top, size_t stack_size, void *heap, const char *source);
void palmpy_smoke_fatal(const char *reason) __attribute__((noreturn));

#endif
