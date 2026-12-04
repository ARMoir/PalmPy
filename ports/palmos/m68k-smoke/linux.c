#include <string.h>

#include "py/gc.h"
#include "py/mphal.h"
#include "smoke.h"
#include "../native-probe/payload.h"
#include "module_tests.h"
#include "../native-probe/examples_source.h"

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

/* Deterministic host model for testing the shared clock API. */
uint32_t palmpy_host_clock(uint32_t op, uint32_t *args) {
    if (op == PALMPY_HOST_LOCALTIME) {
        const uint32_t values[] = {2024, 2, 29, 12, 34, 56, 3};
        memcpy(args, values, sizeof(values));
        return 0;
    }
    if (op == PALMPY_HOST_SLEEP) return args[0] == 0 ? 0 : 1;
    return 1;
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
    if (palmpy_run_source(stack_top, 64 * 1024, gc_heap,
        "print('Editor recovered')") != 0) return 1;
    palmpy_console_init(stack_top, 64 * 1024, gc_heap);
    if (palmpy_console_exec(stack_top, 64 * 1024, "x = 40", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "x + 2", 1) ||
        !palmpy_console_exec(stack_top, 64 * 1024, "raise ValueError('Console error')", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "x + 3", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "help()", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "help('modules')", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "help(42)", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "assert 'append' in dir([])", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "import gc; gc.collect()", 1)) return 1;
    palmpy_console_end();
    palmpy_console_init(stack_top, 64 * 1024, gc_heap);
    if (!palmpy_console_exec(stack_top, 64 * 1024, "x", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "print('Console reset passed')", 1)) return 1;
    palmpy_console_end();
    palmpy_console_init(stack_top, 64 * 1024, gc_heap);
    if (palmpy_console_exec(stack_top, 64 * 1024, palmpy_clock_source, 0) ||
        palmpy_console_exec(stack_top, 64 * 1024, "frame(12, 34, 0)", 1)) return 1;
    palmpy_console_end();
    mp_hal_stdout_tx_strn_cooked("Snake: init VM\n", sizeof("Snake: init VM\n") - 1);
    palmpy_console_init(stack_top, 64 * 1024, gc_heap);
    mp_hal_stdout_tx_strn_cooked("Snake: compile and execute source\n", sizeof("Snake: compile and execute source\n") - 1);
    if (palmpy_console_exec(stack_top, 64 * 1024, palmpy_snake_source, 0)) return 1;
    mp_hal_stdout_tx_strn_cooked("Snake: test movement\n", sizeof("Snake: test movement\n") - 1);
    if (palmpy_console_exec(stack_top, 64 * 1024, "assert next_body([(5,5),(4,5),(3,5)],1,0,(9,9),20,10) == ([(6,5),(5,5),(4,5)],False)", 1)) return 1;
    mp_hal_stdout_tx_strn_cooked("Snake: test vacating tail\n", sizeof("Snake: test vacating tail\n") - 1);
    if (palmpy_console_exec(stack_top, 64 * 1024, "assert next_body([(3,3),(3,4),(2,4),(2,3)],-1,0,(8,8),20,10)[0] is not None", 1)) return 1;
    mp_hal_stdout_tx_strn_cooked("Snake: test growth\n", sizeof("Snake: test growth\n") - 1);
    if (palmpy_console_exec(stack_top, 64 * 1024, "assert next_body([(5,5),(4,5),(3,5)],1,0,(6,5),20,10) == ([(6,5),(5,5),(4,5),(3,5)],True)", 1)) return 1;
    mp_hal_stdout_tx_strn_cooked("Snake: draw frame\n", sizeof("Snake: draw frame\n") - 1);
    if (palmpy_console_exec(stack_top, 64 * 1024, "frame(0)", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "frame(1)", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "print('Examples passed')", 1)) return 1;
    palmpy_console_end();
    if (palmpy_run_source(stack_top, 64 * 1024, gc_heap, module_tests)) return 1;
    if (palmpy_run_source(stack_top, 64 * 1024, gc_heap,
        "import time, datetime\n"
        "assert time.localtime() == (2024,2,29,12,34,56,3,60,-1)\n"
        "d = datetime.datetime.now()\n"
        "assert (d.year,d.month,d.day,d.hour,d.minute,d.second) == (2024,2,29,12,34,56)\n"
        "assert datetime.datetime(2000,2,29).day == 29\n"
        "try:\n    datetime.datetime(1900,2,29)\nexcept ValueError:\n    pass\nelse:\n    assert False\n"
        "time.sleep(0)\n"
        "try:\n    time.sleep(-1)\nexcept ValueError:\n    pass\nelse:\n    assert False\n"
        "print('PASS native_clock')\n")) return 1;
    return 0;
}
