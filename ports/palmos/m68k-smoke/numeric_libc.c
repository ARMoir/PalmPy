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
