#ifndef PALMPY_PAYLOAD_H
#define PALMPY_PAYLOAD_H

#include <stdint.h>

/* Keep every parameter and return value the same width under both C ABIs. */
typedef uint32_t (*probe_callback_t)(void *, const uint8_t *, uint32_t);
typedef uint32_t (*probe_entry_t)(probe_callback_t, void *, void *);

#define PALMPY_RUNTIME_STACK_BYTES 12288u

#define PROBE_CALLBACK_VALUE UINT32_C(0x50414c4d)
#define PROBE_CALLBACK_RESULT UINT32_C(0x50793335)

#endif
