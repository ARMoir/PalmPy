#ifndef PALMPY_PAYLOAD_H
#define PALMPY_PAYLOAD_H

#include <stdint.h>

/* Keep every parameter and return value the same width under both C ABIs. */
typedef uint32_t (*probe_callback_t)(void *, const uint8_t *, uint32_t);
typedef uint32_t (*probe_entry_t)(probe_callback_t, void *, void *);

/* Cross-ABI native service interface: fixed-width arguments only. */
typedef uint32_t (*palmpy_host_call_t)(uint32_t, uint32_t *);
#define PALMPY_HOST_LOCALTIME 1u
#define PALMPY_HOST_SLEEP 2u

/* A null source selects the original, hardware-tested smoke script.
 * All fields are 32-bit pointers under both compiler ABIs. */
struct palmpy_run_context {
    const char *source;
    char *text;
    uint32_t capacity;
    uint32_t length;
    uint32_t truncated;
    uint32_t mode;
    palmpy_host_call_t host_call;
};
#define PALMPY_CONSOLE_INIT 1u
#define PALMPY_CONSOLE_EXEC 2u
#define PALMPY_CONSOLE_END 3u
#define PALMPY_CONSOLE_FILE 4u

#define PALMPY_RUNTIME_STACK_BYTES 12288u

#define PROBE_CALLBACK_VALUE UINT32_C(0x50414c4d)
#define PROBE_CALLBACK_RESULT UINT32_C(0x50793335)

#endif
