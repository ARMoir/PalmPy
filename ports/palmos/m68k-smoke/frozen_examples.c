#include <stdint.h>
#include "py/emitglue.h"
#include "examples_source.h"

/* MicroPython's frozen-source table, in module search order. */
const char mp_frozen_names[] = "clock.py\0snake.py\0benchmark.py\0bench_screen.py\0";
const uint32_t mp_frozen_str_sizes[] = {
    sizeof(PALMPY_CLOCK_SOURCE) - 1,
    sizeof(PALMPY_SNAKE_SOURCE) - 1,
    sizeof(PALMPY_BENCHMARK_SOURCE) - 1,
    sizeof(PALMPY_BENCH_SCREEN_SOURCE) - 1,
    0,
};
const char mp_frozen_str_content[] = PALMPY_CLOCK_SOURCE "\0" PALMPY_SNAKE_SOURCE "\0"
    PALMPY_BENCHMARK_SOURCE "\0" PALMPY_BENCH_SCREEN_SOURCE;
const mp_frozen_module_t *const mp_frozen_mpy_content[] = {NULL};
