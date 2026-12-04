#include <stdint.h>

#include "smoke.h"

// GCC can lower 32-bit multiplication and division to helper calls on the
// 68000. Build these locally so the test can use the distribution compiler
// without depending on a libgcc compiled for a later CPU.

uint32_t __mulsi3(uint32_t left, uint32_t right) {
    // Explicit word operations: never let GCC lower a multiply inside
    // the multiply helper into a recursive call to itself.
    uint32_t low = (uint16_t)left;
    uint32_t hi_left = left >> 16;
    uint32_t hi_right = right >> 16;
    __asm__("mulu.w %1,%0" : "+d"(low) : "d"((uint16_t)right));
    __asm__("mulu.w %1,%0" : "+d"(hi_left) : "d"((uint16_t)right));
    __asm__("mulu.w %1,%0" : "+d"(hi_right) : "d"((uint16_t)left));
    return low + ((hi_left + hi_right) << 16);
}

static uint32_t divide(uint32_t dividend, uint32_t divisor, uint32_t *remainder) {
    if (divisor == 0) {
        palmpy_smoke_fatal("Fatal: 68000 integer helper divided by zero\n");
    }

    uint32_t quotient = 0;
    uint32_t partial = 0;
    for (unsigned int bit = 0; bit < 32; ++bit) {
        uint32_t carry = partial >> 31;
        partial = (partial << 1) | (dividend >> 31);
        dividend <<= 1;
        quotient <<= 1;
        if (carry || partial >= divisor) {
            partial -= divisor;
            quotient |= 1;
        }
    }
    *remainder = partial;
    return quotient;
}

static uint32_t magnitude(int32_t value) {
    return value < 0 ? 0U - (uint32_t)value : (uint32_t)value;
}

uint32_t __udivsi3(uint32_t dividend, uint32_t divisor) {
    uint32_t remainder;
    return divide(dividend, divisor, &remainder);
}

uint32_t __umodsi3(uint32_t dividend, uint32_t divisor) {
    uint32_t remainder;
    divide(dividend, divisor, &remainder);
    return remainder;
}

int32_t __divsi3(int32_t dividend, int32_t divisor) {
    uint32_t remainder;
    uint32_t quotient = divide(magnitude(dividend), magnitude(divisor), &remainder);
    return (dividend < 0) != (divisor < 0) ? (int32_t)(0U - quotient) : (int32_t)quotient;
}

int32_t __modsi3(int32_t dividend, int32_t divisor) {
    uint32_t remainder;
    divide(magnitude(dividend), magnitude(divisor), &remainder);
    return dividend < 0 ? (int32_t)(0U - remainder) : (int32_t)remainder;
}
