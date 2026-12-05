#ifndef PALMPY_PAYLOAD_H
#define PALMPY_PAYLOAD_H

#include <stdint.h>

/* Keep every parameter and return value the same width under both C ABIs. */
typedef uint32_t (*probe_callback_t)(void *, const uint8_t *, uint32_t);
typedef uint32_t (*probe_entry_t)(probe_callback_t, void *, void *);

/* Cross-ABI native service interface: fixed-width arguments only. */
typedef uint32_t (*palmpy_host_call_t)(void *, uint32_t, uint32_t *);
#define PALMPY_HOST_LOCALTIME 1u
#define PALMPY_HOST_SLEEP 2u
#define PALMPY_HOST_SCREEN_OPEN 3u
#define PALMPY_HOST_SCREEN_CLOSE 4u
#define PALMPY_HOST_SCREEN_DRAW 5u
#define PALMPY_HOST_SCREEN_CLEAR 6u
#define PALMPY_HOST_SCREEN_REFRESH 7u
#define PALMPY_HOST_SCREEN_GETCH 8u
#define PALMPY_HOST_SCREEN_KEYPAD 9u
#define PALMPY_HOST_SCREEN_SIZE 10u
#define PALMPY_HOST_POLL_INTERRUPT 11u
#define PALMPY_HOST_SLEEP_INTERRUPTED 2u

#define PALMPY_KEY_DOWN 258
#define PALMPY_KEY_UP 259
#define PALMPY_KEY_LEFT 260
#define PALMPY_KEY_RIGHT 261

uint32_t palmpy_host_service(uint32_t operation, uint32_t *args);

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
    void *host_context;
};
#define PALMPY_CONSOLE_INIT 1u
#define PALMPY_CONSOLE_EXEC 2u
#define PALMPY_CONSOLE_END 3u
#define PALMPY_CONSOLE_FILE 4u

/* Return statuses from executing code in an existing console session. */
#define PALMPY_EXEC_EXCEPTION 2u
#define PALMPY_EXEC_INTERRUPTED 3u

#define PALMPY_RUNTIME_STACK_BYTES 12288u

#define PROBE_CALLBACK_VALUE UINT32_C(0x50414c4d)
#define PROBE_CALLBACK_RESULT UINT32_C(0x50793335)

#endif
