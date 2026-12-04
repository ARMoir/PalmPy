#include "payload.h"

_Static_assert(sizeof(int) == 4 && sizeof(void *) == 4, "expected 32-bit C ABI");
_Static_assert(__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__, "expected big endian");

static volatile uint32_t initialized = UINT32_C(0x12345678);
static volatile uint32_t zeroed;
static volatile uint32_t *volatile data_pointer = &initialized;
static const uint8_t marker[] = { 'P', 'y', '3', '5' };
static const uint8_t *volatile string_pointer = marker;

static uint32_t fold(uint32_t value) {
    return value ^ UINT32_C(0x12345678);
}

static uint32_t (*volatile initialized_function)(uint32_t) = fold;

uint32_t probe_entry(probe_callback_t callback, void *context, void *stack_top) {
    (void)stack_top;
    if (zeroed != 0 || initialized != UINT32_C(0x12345678) || data_pointer != &initialized) {
        return 1;
    }
    *data_pointer ^= PROBE_CALLBACK_VALUE;
    zeroed = initialized_function(initialized);
    if (zeroed != PROBE_CALLBACK_VALUE) {
        return 2;
    }
    if (callback(context, string_pointer, zeroed) != PROBE_CALLBACK_RESULT) {
        return 3;
    }
    return 0;
}
