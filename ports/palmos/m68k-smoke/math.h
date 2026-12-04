/* Freestanding binary64 math interface for PalmPy.
 *
 * The cross compiler's glibc math.h describes the 68881/extended-precision
 * Linux ABI, including private __sin/__cos/__tan prototypes that conflict
 * with the vendored musl kernels. PalmPy instead compiles and links its own
 * MicroPython libm and compiler-rt IEEE-754 arithmetic. No Linux libc/FPU
 * is present in the Palm payload. This header is scoped to the Palm port.
 */
#ifndef PALMPY_FREESTANDING_MATH_H
#define PALMPY_FREESTANDING_MATH_H

#include <float.h>
#include <stdint.h>

typedef float float_t;
typedef double double_t;

/* Each software operation returns its declared precision. */
#undef FLT_EVAL_METHOD
#define FLT_EVAL_METHOD 0

#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
#define INFINITY (__builtin_inff())
#define NAN (__builtin_nanf(""))
#define HUGE_VAL (__builtin_inf())
#define HUGE_VALF (__builtin_inff())
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_PI_4 0.78539816339744830962
#define M_E 2.71828182845904523536

int __fpclassifyd(double);
int __signbitd(double);
#define fpclassify(x) __fpclassifyd((double)(x))
#define signbit(x) __signbitd((double)(x))
#define isnan(x) (fpclassify(x) == FP_NAN)
#define isinf(x) (fpclassify(x) == FP_INFINITE)
#define isfinite(x) (fpclassify(x) >= FP_ZERO)
#define isnormal(x) (fpclassify(x) == FP_NORMAL)

double fabs(double);
float fabsf(float);
double acos(double);
double acosh(double);
double asin(double);
double asinh(double);
double atan(double);
double atan2(double, double);
double atanh(double);
double ceil(double);
double copysign(double, double);
double cos(double);
double cosh(double);
double erf(double);
double erfc(double);
double exp(double);
double expm1(double);
double floor(double);
double fmod(double, double);
double frexp(double, int *);
double ldexp(double, int);
double lgamma(double);
double log(double);
double log10(double);
double log1p(double);
double log2(double);
double nan(const char *);
double modf(double, double *);
double nearbyint(double);
double pow(double, double);
double rint(double);
double round(double);
double scalbn(double, int);
double sin(double);
double sinh(double);
double sqrt(double);
double tan(double);
double tanh(double);
double tgamma(double);
double trunc(double);

#endif
