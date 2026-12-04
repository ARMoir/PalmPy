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
int __fpclassifyd(double);
int __signbitd(double);
int __fpclassify(double x) { return __fpclassifyd(x); }
int __signbit(double x) { return __signbitd(x); }
int __isnan(double x) { return __fpclassifyd(x) == FP_NAN; }
int __isinf(double x) { return __fpclassifyd(x) == FP_INFINITE ? (__signbitd(x) ? -1 : 1) : 0; }
int __finite(double x) { int c = __fpclassifyd(x); return c != FP_NAN && c != FP_INFINITE; }
