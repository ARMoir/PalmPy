#include <string.h>

#include "py/compile.h"
#include "py/cstack.h"
#include "py/gc.h"
#include "py/runtime.h"
#include "py/builtin.h"
#include "py/mperrno.h"
#include "../native-probe/payload.h"
#include "smoke.h"

#if !defined(__mc68000__) || !MP_ENDIANNESS_BIG
#error The CPU smoke test requires a big-endian 68000 target
#endif

_Static_assert(sizeof(int) == 4 && sizeof(void *) == 4, "32-bit C ABI required");
_Static_assert(sizeof(mp_int_t) == 4 && sizeof(mp_uint_t) == 4, "32-bit MicroPython words required");
_Static_assert(_Alignof(mp_obj_t) == 4, "MicroPython object words must be aligned for conservative GC");
_Static_assert(MICROPY_VERSION_MAJOR == 1 && MICROPY_VERSION_MINOR == 29 && MICROPY_VERSION_MICRO == 0
    && MICROPY_VERSION_PRERELEASE == 0, "MicroPython v1.29.0 required");

const char palmpy_help_text[] =
    "PalmPy: Python 3 for Palm OS\n"
    "MicroPython 1.29.0, 68000\n"
    "help() - this guide\n"
    "help(obj) - object details\n"
    "help('modules') - modules\n"
    "dir(obj) - object names\n"
    "Exec runs input; Reset clears the session.\n"
    "exit() or quit() closes the console.\n"
    "Enter a complete block before Exec.\n"
    "Use Graffiti or the Palm keyboard.\n"
    "Tap Stop to interrupt running Python.\n";

#define PALMPY_INTERRUPT_INTERVAL 128
unsigned int palmpy_interrupt_countdown;

void palmpy_poll_interrupt(void) {
    palmpy_interrupt_countdown = PALMPY_INTERRUPT_INTERVAL;
    if (palmpy_host_service(PALMPY_HOST_POLL_INTERRUPT, NULL) == 1) {
        mp_sched_keyboard_interrupt();
    }
}

void palmpy_scan_gc_roots(void **registers) {
    // The register snapshot and active stack are contiguous and word-aligned.
    uintptr_t top = (uintptr_t)MP_STATE_THREAD(stack_top);
    gc_collect_start();
    gc_collect_root(registers, (top - (uintptr_t)registers) / sizeof(*registers));
    gc_collect_end();
}

void nlr_jump_fail(void *value) {
    (void)value;
    palmpy_smoke_fatal("Fatal: exception has no C handler\n");
}

mp_import_stat_t mp_import_stat(const char *path) {
    (void)path;
    return MP_IMPORT_STAT_NO_EXIST;
}

mp_lexer_t *mp_lexer_new_from_file(qstr filename) {
    (void)filename;
    mp_raise_OSError(MP_ENOENT);
}

static int run_python_kind(const char *source, const mp_obj_type_t *expected_exception, mp_parse_input_kind_t kind) {
    nlr_buf_t nlr;
    if (nlr_push(&nlr) == 0) {
        mp_lexer_t *lex = mp_lexer_new_from_str_len(MP_QSTR__lt_stdin_gt_, source, strlen(source), 0);
        qstr source_name = lex->source_name;
        mp_parse_tree_t tree = mp_parse(lex, kind);
        mp_obj_t module = mp_compile(&tree, source_name, kind == MP_PARSE_SINGLE_INPUT);
        mp_call_function_0(module);
        nlr_pop();
        return expected_exception == NULL ? 0 : PALMPY_EXEC_EXCEPTION;
    }
    mp_obj_t exception = MP_OBJ_FROM_PTR(nlr.ret_val);
    const mp_obj_type_t *type = mp_obj_get_type(exception);
    if (type == expected_exception) {
        return 0;
    }
    mp_obj_print_exception(&mp_plat_print, exception);
    return type == &mp_type_KeyboardInterrupt ? PALMPY_EXEC_INTERRUPTED : PALMPY_EXEC_EXCEPTION;
}

static bool run_python(const char *source, const mp_obj_type_t *expected_exception) {
    return run_python_kind(source, expected_exception, MP_PARSE_FILE_INPUT) == 0;
}
void palmpy_console_init(void *stack_top, size_t stack_size, void *heap) {
    /* The standalone port reuses the same storage for independent VMs.
     * Clear stale GC roots, NLR state and cached VM pointers before rebuilding
     * the heap. This matches the zeroed state of a newly loaded Palm payload. */
    memset(&mp_state_ctx, 0, sizeof(mp_state_ctx));
    mp_cstack_init_with_top(stack_top, stack_size);
    gc_init(heap, (uint8_t *)heap + PALMPY_SMOKE_HEAP_SIZE);
    mp_init();
    palmpy_interrupt_countdown = PALMPY_INTERRUPT_INTERVAL;
}
int palmpy_console_exec(void *stack_top, size_t stack_size, const char *source, int single) {
    mp_cstack_init_with_top(stack_top, stack_size);
    palmpy_interrupt_countdown = PALMPY_INTERRUPT_INTERVAL;
    return run_python_kind(source, NULL, single ? MP_PARSE_SINGLE_INPUT : MP_PARSE_FILE_INPUT);
}
void palmpy_console_end(void) {
    mp_deinit();
}
int palmpy_run_smoke(void *stack_top, size_t stack_size, void *heap) {
    static const char smoke_script[] =
        "import gc, sys\n"
        "assert sys.byteorder == 'big'\n"
        "print('Hello from PalmPy!')\n"
        "def exercise(seed):\n"
        "    saved = [seed, bytes(128)]\n"
        "    assert 12345 * seed == 382695\n"
        "    assert (123456 // seed, 123456 % seed) == (3982, 14)\n"
        "    try:\n"
        "        1 // (seed - 31)\n"
        "    except ZeroDivisionError:\n"
        "        pass\n"
        "    else:\n"
        "        raise AssertionError('expected division to fail')\n"
        "    for i in range(512):\n"
        "        bytes(256)\n"
        "        if i % 200 == 199:\n"
        "            gc.collect()\n"
        "    try:\n"
        "        bytes(65536)\n"
        "    except MemoryError:\n"
        "        pass\n"
        "    else:\n"
        "        raise AssertionError('allocation unexpectedly succeeded')\n"
        "    gc.collect()\n"
        "    assert saved == [31, bytes(128)]\n"
        "    assert gc.mem_free() > 16384\n"
        "exercise(31)\n"
        "print('Python arithmetic, exceptions and GC passed')\n";

    const volatile uint32_t endian_probe = UINT32_C(0x01020304);
    if (*(const volatile uint8_t *)&endian_probe != 1) {
        return 1;
    }
    palmpy_console_init(stack_top, stack_size, heap);
    mp_printf(&mp_plat_print, "MicroPython %d.%d.%d, m68000 big-endian, %u-byte GC heap\n",
        MICROPY_VERSION_MAJOR, MICROPY_VERSION_MINOR, MICROPY_VERSION_MICRO, PALMPY_SMOKE_HEAP_SIZE);
    bool passed = run_python(smoke_script, NULL)
        && run_python("import math, cmath\nassert math.isclose(math.sqrt(2), 1.4142135623730951)\nassert 3 / 2 == 1.5\nassert 2 ** 100 > 2 ** 99\nassert abs(3+4j) == 5.0", NULL)
        && run_python("raise ValueError('caught by C')", &mp_type_ValueError)
        && run_python("print('Uncaught Python exception crossed the C boundary')", NULL);
    mp_deinit();
    return passed ? 0 : 1;
}

/* A fresh interpreter for each editor run; exceptions become text output. */
int palmpy_run_source(void *stack_top, size_t stack_size, void *heap, const char *source) {
    palmpy_console_init(stack_top, stack_size, heap);
    bool passed = run_python(source, NULL);
    mp_deinit();
    return passed ? 0 : 1;
}

/* In-memory io is available, but no filesystem backend is installed yet.
 * Do not silently pretend to open a file. */
static mp_obj_t palmpy_open(size_t n_args, const mp_obj_t *args, mp_map_t *kwargs) {
    (void)n_args;
    (void)args;
    (void)kwargs;
    mp_raise_NotImplementedError(MP_ERROR_TEXT("file storage not implemented"));
}
MP_DEFINE_CONST_FUN_OBJ_KW(mp_builtin_open_obj, 1, palmpy_open);

/* Some cross-compiler headers lower memset to a fortified libc entry.
 * Keep its bounds check even though the payload has no host libc. */
void *__memset_chk(void *dest, int value, size_t count, size_t capacity) {
    if (count > capacity) {
        palmpy_smoke_fatal("Fatal: memset bounds check failed\n");
    }
    return memset(dest, value, count);
}
