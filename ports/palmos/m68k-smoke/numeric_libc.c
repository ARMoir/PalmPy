/* Minimal libc math entry points used by the freestanding VM and libm.
 * No host FPU or floating-point environment is required. */
#include <stdint.h>
#include <math.h>
#undef fabs
#undef fabsf
double fabs(double x) {
    union { double f; uint64_t u; } v = { x };
    v.u &= UINT64_C(0x7fffffffffffffff);
    return v.f;
}
float fabsf(float x) {
    union { float f; uint32_t u; } v = { x };
    v.u &= UINT32_C(0x7fffffff);
    return v.f;
}

/* The bundled libm copysign.c is debug-only. Provide the release-build
 * implementation directly using the IEEE-754 sign bit, independent of
 * compiler bitfield ordering. */
double copysign(double x, double y) {
    union { double f; uint64_t u; } a = { x }, b = { y };
    a.u = (a.u & UINT64_C(0x7fffffffffffffff)) |
          (b.u & UINT64_C(0x8000000000000000));
    return a.f;
}

/* MicroPython's parser calls nan("") for the Python nan literal.
 * Payload tags are not used by Python; return a quiet binary64 NaN. */
double nan(const char *tag) {
    (void)tag;
    union { double f; uint64_t u; } v;
    v.u = UINT64_C(0x7ff8000000000000);
    return v.f;
}
