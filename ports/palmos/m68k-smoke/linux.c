#include <string.h>

#include "py/gc.h"
#include "py/mphal.h"
#include "smoke.h"
#include "../native-probe/payload.h"
#include "module_tests.h"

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

/* Deterministic host fixture for the clock, curses, and Stop APIs. */
static unsigned int screen_opens, screen_closes, screen_frames, screen_keys;
static bool screen_active;
static bool saw_clock, saw_snake;
static unsigned int interrupt_countdown, interrupts_delivered;
static bool interrupt_sleep;

uint32_t palmpy_host_service(uint32_t op, uint32_t *args) {
    if (op == PALMPY_HOST_LOCALTIME) {
        const uint32_t values[] = {2024, 2, 29, 12, 34, 56, 3};
        memcpy(args, values, sizeof(values));
        return 0;
    }
    if (op == PALMPY_HOST_SLEEP) {
        if (interrupt_sleep && args[0] == 3) {
            interrupt_sleep = false;
            return PALMPY_HOST_SLEEP_INTERRUPTED;
        }
        return args[0] == 0 ? 0 : 1;
    }
    if (op == PALMPY_HOST_POLL_INTERRUPT) {
        if (interrupt_countdown != 0 && --interrupt_countdown == 0) {
            ++interrupts_delivered;
            return 1;
        }
        return 0;
    }
    if (op == PALMPY_HOST_SCREEN_OPEN && !screen_active) {
        screen_active = true;
        ++screen_opens;
        screen_keys = 0;
        return 0;
    }
    if (!screen_active) return 1;
    switch (op) {
        case PALMPY_HOST_SCREEN_CLOSE:
            screen_active = false;
            ++screen_closes;
            return 0;
        case PALMPY_HOST_SCREEN_SIZE:
            args[0] = 14;
            args[1] = 22;
            return 0;
        case PALMPY_HOST_SCREEN_DRAW: {
            const char *text = (const char *)(uintptr_t)args[2];
            saw_clock |= args[0] == 0 && args[3] == 22 && memcmp(text, "   ~", 4) == 0;
            saw_snake |= args[0] == 13 && args[3] >= 8 && memcmp(text, "Score: 0", 8) == 0;
            return args[0] >= 14 || args[1] > 22 || args[3] > 22 - args[1];
        }
        case PALMPY_HOST_SCREEN_REFRESH:
            ++screen_frames;
            return 0;
        case PALMPY_HOST_SCREEN_GETCH:
            args[0] = screen_keys++ == 0 ? PALMPY_KEY_UP : 'q';
            return 0;
        case PALMPY_HOST_SCREEN_CLEAR:
        case PALMPY_HOST_SCREEN_KEYPAD:
            return 0;
    }
    return 1;
}

static bool test_console_interrupts(void *stack_top) {
    const size_t stack_size = 64 * 1024;
    if (palmpy_console_exec(stack_top, stack_size, "sentinel = [731]", 1)) {
        return false;
    }

    interrupt_countdown = 4;
    if (palmpy_console_exec(stack_top, stack_size, "while True:\n    pass\n", 1) != PALMPY_EXEC_INTERRUPTED
        || interrupts_delivered != 1
        || palmpy_console_exec(stack_top, stack_size,
            "assert sentinel == [731]\nprint('PASS prompt_interrupt')\n", 0)) {
        return false;
    }

    interrupt_countdown = 4;
    if (palmpy_console_exec(stack_top, stack_size,
            "def spin():\n    while True:\n        pass\n"
            "started = 1\nspin()\nstarted = 2\n", 0) != PALMPY_EXEC_INTERRUPTED
        || interrupts_delivered != 2
        || palmpy_console_exec(stack_top, stack_size,
            "assert started == 1 and sentinel == [731]\nprint('PASS memo_interrupt')\n", 0)) {
        return false;
    }

    interrupt_countdown = 4;
    if (palmpy_console_exec(stack_top, stack_size,
            "caught = 0\n"
            "try:\n    spin()\nexcept KeyboardInterrupt:\n    caught += 1\n"
            "for i in range(1024):\n    pass\n"
            "assert caught == 1 and sentinel == [731]\n"
            "print('PASS caught_interrupt')\n", 0)
        || interrupts_delivered != 3) {
        return false;
    }

    interrupt_sleep = true;
    return palmpy_console_exec(stack_top, stack_size,
        "import time\n"
        "try:\n    time.sleep(3)\nexcept KeyboardInterrupt:\n    caught += 1\n"
        "time.sleep(0)\n"
        "assert caught == 2 and sentinel == [731]\n"
        "print('PASS sleep_interrupt')\n", 0) == 0 && !interrupt_sleep;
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
    if (!test_console_interrupts(stack_top)) return 1;
    palmpy_console_end();
    palmpy_console_init(stack_top, 64 * 1024, gc_heap);
    if (!palmpy_console_exec(stack_top, 64 * 1024, "x", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "print('Console reset passed')", 1)) return 1;
    palmpy_console_end();
    palmpy_console_init(stack_top, 64 * 1024, gc_heap);
    if (palmpy_console_exec(stack_top, 64 * 1024, "import gc; keep = [17]; clock = 41; snake = 42", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "__import__('clock').run()", 0) ||
        palmpy_console_exec(stack_top, 64 * 1024, "__import__('snake').run()", 0) ||
        palmpy_console_exec(stack_top, 64 * 1024, "__import__('snake').run()", 0) ||
        palmpy_console_exec(stack_top, 64 * 1024,
            "import curses\n"
            "def failing(window):\n    raise ValueError('window callback failed')\n"
            "try:\n    curses.wrapper(failing)\nexcept ValueError:\n    pass\nelse:\n    assert False\n", 0) ||
        palmpy_console_exec(stack_top, 64 * 1024,
            "gc.collect()\n"
            "assert (keep, clock, snake) == ([17], 41, 42)\n"
            "from snake import next_body\n"
            "assert next_body([(5,5),(4,5),(3,5)],1,0,(9,9),20,10) == ([(6,5),(5,5),(4,5)],False)\n"
            "assert next_body([(3,3),(3,4),(2,4),(2,3)],-1,0,(8,8),20,10)[0] is not None\n"
            "assert next_body([(5,5),(4,5),(3,5)],1,0,(6,5),20,10) == ([(6,5),(5,5),(4,5),(3,5)],True)\n"
            "print('PASS examples_session')\n", 0) ||
        screen_active || screen_opens != 4 || screen_closes != 4 || screen_frames < 5 ||
        !saw_clock || !saw_snake) return 1;
    palmpy_console_end();
    palmpy_console_init(stack_top, 64 * 1024, gc_heap);
    unsigned int before_frames = screen_frames;
    if (palmpy_console_exec(stack_top, 64 * 1024, "keep = 17", 1) ||
        palmpy_console_exec(stack_top, 64 * 1024, "__import__('benchmark').run()", 0) ||
        palmpy_console_exec(stack_top, 64 * 1024, "__import__('bench_screen').run()", 0) ||
        palmpy_console_exec(stack_top, 64 * 1024,
            "from benchmark import integer_work, float_work, allocation_work\n"
            "assert integer_work(100000) == 42490\n"
            "assert float_work(2000) == 86178\n"
            "assert allocation_work(5000) == 63510\n"
            "assert keep == 17\n"
            "print('PASS benchmarks')\n", 0) ||
        screen_active || screen_opens != 5 || screen_closes != 5 ||
        screen_frames != before_frames + 60) return 1;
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
