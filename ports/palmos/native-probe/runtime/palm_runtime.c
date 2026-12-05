#include <setjmp.h>
#include <string.h>

#include "py/mphal.h"
#include "payload.h"
#include "smoke.h"

static _Alignas(MICROPY_BYTES_PER_GC_BLOCK) uint8_t gc_heap[PALMPY_SMOKE_HEAP_SIZE];
static probe_callback_t write_output;
static void *output_context;
static jmp_buf abort_smoke;
static palmpy_host_call_t native_host;
static void *native_host_context;

uint32_t palmpy_host_service(uint32_t op, uint32_t *args) {
    return native_host ? native_host(native_host_context, op, args) : op != PALMPY_HOST_POLL_INTERRUPT;
}

void mp_hal_stdout_tx_strn_cooked(const char *str, size_t len) {
    while (len != 0) {
        uint32_t written = write_output(output_context, (const uint8_t *)str, len);
        if (written == 0 || written > len) {
            longjmp(abort_smoke, 1);
        }
        str += written;
        len -= written;
    }
}

void palmpy_smoke_fatal(const char *reason) {
    write_output(output_context, (const uint8_t *)reason, strlen(reason));
    longjmp(abort_smoke, 1);
}

uint32_t probe_entry(probe_callback_t callback, void *context, void *stack_top) {
    write_output = callback;
    output_context = context;
    if (setjmp(abort_smoke) != 0) {
        return 1;
    }
    const struct palmpy_run_context *run = context;
    native_host = run->host_call;
    native_host_context = run->host_context;
    if (run->mode == PALMPY_CONSOLE_INIT) {
        palmpy_console_init(stack_top, PALMPY_RUNTIME_STACK_BYTES, gc_heap);
        return 0;
    }
    if (run->mode == PALMPY_CONSOLE_EXEC || run->mode == PALMPY_CONSOLE_FILE) {
        return palmpy_console_exec(stack_top, PALMPY_RUNTIME_STACK_BYTES, run->source,
            run->mode == PALMPY_CONSOLE_EXEC);
    }
    if (run->mode == PALMPY_CONSOLE_END) {
        palmpy_console_end();
        return 0;
    }
    if (run->source != NULL) {
        return palmpy_run_source(stack_top, PALMPY_RUNTIME_STACK_BYTES, gc_heap, run->source);
    }
    return palmpy_run_smoke(stack_top, PALMPY_RUNTIME_STACK_BYTES, gc_heap);
}
