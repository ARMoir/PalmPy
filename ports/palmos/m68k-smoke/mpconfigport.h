#ifndef MICROPY_INCLUDED_PALMPY_CPU_MPCONFIGPORT_H
#define MICROPY_INCLUDED_PALMPY_CPU_MPCONFIGPORT_H

#include <alloca.h>

#define MICROPY_HW_BOARD_NAME "PalmPy smoke"
#define MICROPY_HW_MCU_NAME "m68000"
#define MICROPY_CONFIG_ROM_LEVEL (MICROPY_CONFIG_ROM_LEVEL_MINIMUM)
#define MICROPY_ENABLE_COMPILER (1)
#define MICROPY_ENABLE_EXTERNAL_IMPORT (1)
#define MICROPY_MODULE_FROZEN_STR (1)
/* v1.29's mixed frozen-module lookup counts source entries only when both
 * readers are enabled. All bundled applications are frozen source here. */
#define MICROPY_MODULE_FROZEN_MPY (1)
#define MICROPY_ENABLE_GC (1)
#define MICROPY_ERROR_REPORTING (MICROPY_ERROR_REPORTING_NORMAL)
#define MICROPY_PY_GC (1)
#define MICROPY_PY_SYS_ARGV (0)
#define MICROPY_PY_SYS_EXIT (0)
#define MICROPY_PY_SYS_MODULES (0)
#define MICROPY_PY_SYS_PATH (1)
#define MICROPY_STACK_CHECK (1)
#define MICROPY_KBD_EXCEPTION (1)

/* Check for Stop at intervals between bytecode branches. Keep the common
 * path to a decrement and branch on the original 68000. */
extern unsigned int palmpy_interrupt_countdown;
void palmpy_poll_interrupt(void);
#define MICROPY_VM_HOOK_LOOP \
    if (--palmpy_interrupt_countdown == 0) { \
        palmpy_poll_interrupt(); \
    }

#define MICROPY_PY_BUILTINS_HELP (1)
#define MICROPY_PY_BUILTINS_HELP_MODULES (1)
#define MICROPY_PY_BUILTINS_HELP_NUM_COLUMNS (1)
#define MICROPY_PY_BUILTINS_HELP_TEXT palmpy_help_text
#define MICROPY_PY_BUILTINS_DIR (1)
extern const char palmpy_help_text[];

/* PY86-compatible numerics, with software IEEE-754 binary64 on the 68000.
 * 16-bit MPZ digits use the CPU's efficient word multiplication.
 * Approximate decimal formatting avoids an extended-precision FP dependency. */
#define MICROPY_LONGINT_IMPL (MICROPY_LONGINT_IMPL_MPZ)
#define MPZ_DIG_SIZE (16)
#define MICROPY_FLOAT_IMPL (MICROPY_FLOAT_IMPL_DOUBLE)
#define MICROPY_FLOAT_FORMAT_IMPL (MICROPY_FLOAT_FORMAT_IMPL_APPROX)
#define MICROPY_PY_BUILTINS_COMPLEX (1)
#define MICROPY_PY_MATH (1)
/* Use MicroPython's existing log2 fallback with bundled libm. */
#define MP_NEED_LOG2 (1)
#define MICROPY_PY_MATH_CONSTANTS (1)
#define MICROPY_PY_MATH_SPECIAL_FUNCTIONS (1)
#define MICROPY_PY_MATH_FACTORIAL (1)
#define MICROPY_PY_MATH_ISCLOSE (1)
#define MICROPY_PY_CMATH (1)
/* Portable standard library. Keep the existing 32 KiB GC heap. */
#define MICROPY_PY_JSON (1)
#define MICROPY_PY_IO (1)
#define MICROPY_PY_ERRNO (1)
#define MICROPY_USE_INTERNAL_ERRNO (1)
#define MICROPY_PY_RE (1)
#define MICROPY_PY_RE_MATCH_GROUPS (1)
#define MICROPY_PY_RE_MATCH_SPAN_START_END (1)
#define MICROPY_PY_RE_SUB (1)
#define MICROPY_PY_HASHLIB (1)
#define MICROPY_PY_HASHLIB_SHA256 (1)
#define MICROPY_PY_HASHLIB_MD5 (0)
#define MICROPY_PY_HASHLIB_SHA1 (0)
#define MICROPY_PY_RANDOM (1)
#define MICROPY_PY_RANDOM_EXTRA_FUNCS (1)
#define MICROPY_PY_BUILTINS_SLICE (1)
#define MICROPY_PY_STRUCT (1)
#define MICROPY_PY_COLLECTIONS (1)
#define MICROPY_PY_ARRAY (1)
#define MICROPY_PY_BUILTINS_BYTEARRAY (1)

typedef long mp_off_t;

#endif
