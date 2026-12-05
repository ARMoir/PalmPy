#include <PalmOS.h>
#include "payload.h"

_Static_assert(sizeof(int) == 2 && sizeof(UInt16) == 2 && sizeof(UInt32) == 4, "expected Palm SDK ABI");
_Static_assert(sizeof(void *) == 4, "expected 32-bit pointers");
_Static_assert(__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__, "expected big endian");

/* The meta resource has a header, per-segment sizes, then virtual relocation addresses. */
struct payload_header {
    uint32_t segments;
    uint32_t entry_address;
    uint32_t fixups;
};

struct payload_segment {
    uint32_t file_size;
    uint32_t memory_size;
};

struct loaded_segment {
    void *allocation;
    uint8_t *image;
    Boolean storage;
};

#define MAX_SEGMENTS 6
#define MAX_SEGMENT_BYTES (60UL * 1024UL)
#ifdef PALMPY_EDITOR
#define CODE_FEATURE_CREATOR 'PyEd'
#else
#define CODE_FEATURE_CREATOR 'PyPy'
#endif
#define CODE_FEATURE_BASE 0x7100


_Static_assert(sizeof(struct payload_header) == 12, "payload header layout differs from packager");
_Static_assert(sizeof(struct payload_segment) == 8, "segment layout differs from packager");

#ifdef PALMPY_RUNTIME

uint32_t palmpy_call_payload(probe_entry_t entry, probe_callback_t callback, void *context, void *stack_top);

#ifdef PALMPY_EDITOR
#include "examples_ui.h"
static uint32_t palmpy_poll_interrupt(struct palmpy_screen *screen);
#endif

/* Callable from the 32-bit payload; Palm OS traps stay in the SDK ABI. */
static uint32_t host_call(void *context, uint32_t operation, uint32_t *args) {
    if (operation == PALMPY_HOST_POLL_INTERRUPT) {
        #ifdef PALMPY_EDITOR
        return palmpy_poll_interrupt(context);
        #else
        return 0;
        #endif
    }
    if (operation == PALMPY_HOST_LOCALTIME) {
        DateTimeType dt;
        TimSecondsToDateTime(TimGetSeconds(), &dt);
        args[0] = dt.year; args[1] = dt.month; args[2] = dt.day;
        args[3] = dt.hour; args[4] = dt.minute; args[5] = dt.second;
        args[6] = (dt.weekDay + 6) % 7; /* Python: Monday=0 */
        return 0;
    }
    if (operation == PALMPY_HOST_SLEEP) {
        uint32_t seconds = args[0];
        while (seconds) {
            /* Avoid a 32-bit multiply helper in the freestanding SDK ABI. */
            UInt16 ticks = SysTicksPerSecond();
            #ifdef PALMPY_EDITOR
            struct palmpy_screen *screen = context;
            if (screen && screen->stop_control && !screen->form) {
                UInt16 slice_limit = ticks / 8 + 1;
                while (ticks != 0) {
                    UInt16 slice = ticks < slice_limit ? ticks : slice_limit;
                    SysTaskDelay((Int32)slice);
                    if (palmpy_poll_interrupt(screen)) {
                        return PALMPY_HOST_SLEEP_INTERRUPTED;
                    }
                    ticks -= slice;
                }
            } else
            #endif
            {
                SysTaskDelay((Int32)ticks);
            }
            --seconds;
        }
        return 0;
    }
    #ifdef PALMPY_EDITOR
    return palmpy_screen_call(context, operation, args);
    #else
    (void)context;
    return 1;
    #endif
}

static uint32_t output_callback(void *context, const uint8_t *bytes, uint32_t length) {
    struct palmpy_run_context *output = context;
    uint32_t available = output->capacity - output->length - 1;
    uint32_t count = length < available ? length : available;
    for (uint32_t i = 0; i < count; ++i) {
        output->text[output->length + i] = (char)bytes[i];
    }
    output->length += count;
    output->text[output->length] = '\0';
    if (count < length) {
        output->truncated = 1;
    }
    /* Keep running even when the output window is full. */
    return length;
}
#endif

#ifndef PALMPY_RUNTIME
static uint32_t test_callback(void *context, const uint8_t *marker, uint32_t value) {
    (void)context;
    uint8_t copy[4];
    MemMove(copy, marker, sizeof(copy));
    if (copy[0] == 'P' && copy[1] == 'y' && copy[2] == '3' && copy[3] == '5' && value == PROBE_CALLBACK_VALUE) {
        return PROBE_CALLBACK_RESULT;
    }
    return 0;
}
#endif

static uint8_t *align_word(void *allocation) {
    return (uint8_t *)(((uintptr_t)allocation + 3) & ~(uintptr_t)3);
}

static Boolean write_segment(const struct loaded_segment *segment, UInt32 offset,
    const void *bytes, UInt32 size) {
    #ifdef PALMPY_RUNTIME
    if (segment->storage) {
        UInt32 alignment = (UInt32)(segment->image - (uint8_t *)segment->allocation);
        return DmWrite(segment->allocation, alignment + offset, bytes, size) == errNone;
    }
    #endif
    MemMove(segment->image + offset, bytes, (Int32)size);
    return true;
}

static Boolean copy_segment(DmResID index, struct loaded_segment *segment, uint32_t size) {
    MemHandle resource = DmGet1Resource('PyIm', index);
    if (resource == NULL) {
        return false;
    }
    const uint8_t *bytes = MemHandleLock(resource);
    Boolean valid = bytes != NULL && MemHandleSize(resource) == size;
    if (bytes != NULL) {
        if (valid) {
            valid = write_segment(segment, 0, bytes, size);
        }
        MemHandleUnlock(resource);
    }
    DmReleaseResource(resource);
    return valid;
}

static Boolean load_segments(uint32_t count, const struct payload_segment *segments,
    struct loaded_segment *loaded, const Char **reason) {
    #ifdef PALMPY_RUNTIME
    UInt32 rom = 0;
    Boolean feature_memory = FtrGet(sysFtrCreator, sysFtrNumROMVersion, &rom) == errNone
        && rom >= sysMakeROMVersion(3, 1, 0, sysROMStageRelease, 0);
    #endif
    for (uint32_t index = 0; index < count; ++index) {
        uint32_t file_size = segments[index].file_size;
        uint32_t memory_size = segments[index].memory_size;
        if (file_size > memory_size || memory_size > MAX_SEGMENT_BYTES) {
            *reason = "Invalid bank size";
            return false;
        }
        if (memory_size == 0) {
            continue;
        }
        #ifdef PALMPY_RUNTIME
        /* Code banks have no writable data. Relocate temporary copies in
         * feature memory, not the installed resources. Data/BSS stay in
         * the dynamic heap for ordinary C stores and conservative GC. */
        if (feature_memory && (index == 0 || index == 1 || index == 4 || index == 5)
                && file_size == memory_size) {
            if (FtrPtrNew(CODE_FEATURE_CREATOR, CODE_FEATURE_BASE + (UInt16)index,
                    memory_size + 3, &loaded[index].allocation) != errNone) {
                *reason = "Storage code allocation failed";
                return false;
            }
            loaded[index].storage = true;
        } else
        #endif
        {
            loaded[index].allocation = MemPtrNew(memory_size + 3);
            if (loaded[index].allocation == NULL) {
                *reason = "Dynamic bank allocation failed";
                return false;
            }
        }
        loaded[index].image = align_word(loaded[index].allocation);
        if (!loaded[index].storage) MemSet(loaded[index].image, (Int32)memory_size, 0);
        if (file_size != 0 && !copy_segment((DmResID)index, &loaded[index], file_size)) {
            *reason = "Bank resource copy failed";
            return false;
        }
    }
    return true;
}

static Boolean relocate(const struct payload_header *header, const struct payload_segment *segments,
    const struct loaded_segment *loaded) {
    const uint32_t *fixups = (const uint32_t *)(segments + header->segments);
    uint32_t previous = 0;
    for (uint32_t i = 0; i < header->fixups; ++i) {
        uint32_t address = fixups[i];
        uint32_t segment = address >> 16;
        uint32_t offset = address & UINT16_MAX;
        if (segment >= header->segments || offset % 2 || offset + 4 > segments[segment].file_size ||
            (i != 0 && address < previous + 4)) {
            return false;
        }
        uint32_t *location = (uint32_t *)(loaded[segment].image + offset);
        uint32_t target = *location >> 16;
        uint32_t target_offset = *location & UINT16_MAX;
        if (target >= header->segments || loaded[target].image == NULL || target_offset > segments[target].memory_size) {
            return false;
        }
        uint32_t value = (uintptr_t)loaded[target].image + target_offset;
        if (!write_segment(&loaded[segment], offset, &value, sizeof(value))) return false;
        previous = address;
    }
    return true;
}

static UInt32 call_status(probe_entry_t entry, probe_callback_t callback, void *context) {
    #ifdef PALMPY_RUNTIME
    void *stack = MemPtrNew(PALMPY_RUNTIME_STACK_BYTES + 3);
    if (stack == NULL) {
        return 1;
    }
    void *stack_top = align_word(stack) + PALMPY_RUNTIME_STACK_BYTES;
    UInt32 passed = palmpy_call_payload(entry, callback, context, stack_top);
    MemPtrFree(stack);
    return passed;
    #else
    return entry(callback, context, NULL);
    #endif
}

static Boolean prepare_segments(const struct payload_header *header, uint32_t length,
    struct loaded_segment *loaded, probe_entry_t *entry, const Char **reason) {
    *reason = "Invalid payload metadata";
    if (length < sizeof(*header) || length % 4 != 0 || header->segments == 0 || header->segments > MAX_SEGMENTS) {
        return false;
    }
    uint32_t table_size = sizeof(*header) + header->segments * sizeof(struct payload_segment);
    if (length < table_size || header->fixups == 0 || header->fixups != (length - table_size) / 4) {
        return false;
    }
    const struct payload_segment *segments = (const struct payload_segment *)(header + 1);
    uint32_t entry_segment = header->entry_address >> 16;
    uint32_t entry_offset = header->entry_address & UINT16_MAX;
    if (entry_segment >= header->segments || entry_offset % 2 != 0 || entry_offset >= segments[entry_segment].file_size) {
        return false;
    }

    if (!load_segments(header->segments, segments, loaded, reason)) return false;
    *reason = "Payload relocation failed";
    if (!relocate(header, segments, loaded)) return false;
    *entry = (probe_entry_t)(loaded[entry_segment].image + entry_offset);
    *reason = NULL;
    return true;
}
static void free_segments(struct loaded_segment *loaded) {
    for (uint32_t index = 0; index < MAX_SEGMENTS; ++index) {
        if (loaded[index].allocation != NULL) {
            #ifdef PALMPY_RUNTIME
            if (loaded[index].storage) {
                FtrPtrFree(CODE_FEATURE_CREATOR, CODE_FEATURE_BASE + (UInt16)index);
            } else
            #endif
            {
                MemPtrFree(loaded[index].allocation);
            }
            loaded[index].allocation = NULL;
        }
    }
}
static Boolean open_image(struct loaded_segment *loaded, probe_entry_t *entry, const Char **reason) {
    *reason = "Missing payload metadata";
    MemHandle resource = DmGet1Resource('PyRl', 0);
    if (resource == NULL) {
        return false;
    }

    uint32_t length = MemHandleSize(resource);
    const struct payload_header *header = MemHandleLock(resource);
    Boolean passed = header != NULL && prepare_segments(header, length, loaded, entry, reason);
    if (header != NULL) {
        MemHandleUnlock(resource);
    }
    DmReleaseResource(resource);
    return passed;
}

#ifndef PALMPY_EDITOR
static Boolean run_image(probe_callback_t callback, void *context) {
    struct loaded_segment loaded[MAX_SEGMENTS];
    MemSet(loaded, sizeof(loaded), 0);
    probe_entry_t entry = NULL;
    const Char *reason;
    Boolean passed = open_image(loaded, &entry, &reason) && call_status(entry, callback, context) == 0;
    free_segments(loaded);
    return passed;
}
#endif
#ifdef PALMPY_EDITOR
#include "editor.h"
#endif

UInt32 __attribute__((section(".start"))) palmpy_start(void) {
    SysAppInfoPtr app;
    void *previous;
    void *globals;
    if (SysAppStartup(&app, &previous, &globals) != errNone) {
        return 1;
    }
    if (app->cmd == sysAppLaunchCmdNormalLaunch) {
        #if defined(PALMPY_EDITOR)
        palmpy_editor();
        #elif defined(PALMPY_RUNTIME)
        char text[192];
        struct palmpy_run_context output;
        output.source = NULL;
        output.text = text;
        output.capacity = sizeof(text);
        output.length = 0;
        output.truncated = 0;
        output.mode = 0;
        output.host_call = host_call;
        output.host_context = NULL;
        text[0] = '\0';
        Boolean passed = run_image(output_callback, &output);
        FrmCustomAlert(passed ? 1000 : 1001, text, "", "");
        #else
        FrmAlert(run_image(test_callback, NULL) ? 1000 : 1001);
        #endif
    }
    SysAppExit(app, previous, globals);
    return 0;
}
