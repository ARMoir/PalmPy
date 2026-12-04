#include <string.h>

#include "py/gc.h"
#include "py/mphal.h"
#include "smoke.h"

static _Alignas(MICROPY_BYTES_PER_GC_BLOCK) uint8_t gc_heap[PALMPY_SMOKE_HEAP_SIZE];

long palmpy_linux_write(const char *buf, size_t len);
MP_NORETURN void palmpy_linux_exit(int status);

void mp_hal_stdout_tx_strn_cooked(const char *str, size_t len) {
    while (len != 0) {
        long written = palmpy_linux_write(str, len);
        if (written <= 0) {
            palmpy_linux_exit(2);
        }
        str += written;
        len -= written;
    }
}

void palmpy_smoke_fatal(const char *reason) {
    mp_hal_stdout_tx_strn_cooked(reason, strlen(reason));
    palmpy_linux_exit(3);
}

int palmpy_smoke_main(void *stack_top) {
    if (palmpy_run_smoke(stack_top, 64 * 1024, gc_heap) != 0) {
        return 1;
    }
    if (palmpy_run_source(stack_top, 64 * 1024, gc_heap,
        "for n in range(3):\n    print(n * n)\nprint('Editor script passed')\n") != 0) {
        return 1;
    }
    /* An exception must return to the caller, rather than halt the runtime. */
    if (palmpy_run_source(stack_top, 64 * 1024, gc_heap,
        "raise ValueError('Editor exception')") == 0) {
        return 1;
    }
    return palmpy_run_source(stack_top, 64 * 1024, gc_heap,
        "print('Editor recovered')");
}
