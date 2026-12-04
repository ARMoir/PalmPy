/* Cooperative Python examples: native Palm event loop controls updates and exit. */
#include "examples_source.h"
#define EXAMPLE_FORM 2300
#define EXAMPLE_UP 2301
#define EXAMPLE_RIGHT 2304
#define EXAMPLE_DONE 2305
static void draw_example(const char *text) {
    RectangleType region;
    RctSetRectangle(&region, 0, 15, 160, 127);
    WinEraseRectangle(&region, 0);
    Coord x = 3, y = 16;
    for (; *text && y < 142; ++text) {
        if (*text == '\n') { x = 3; y += 9; continue; }
        if (x < 154 && *text != ' ') WinDrawChars(text, 1, x, y);
        x += 7;
    }
}
static void digit_pair(char *out, UInt16 value) {
    out[0] = value < 10 ? ' ' : '0' + value / 10;
    out[1] = '0' + value % 10;
}
static Boolean palmpy_example(FormPtr parent, Boolean clock) {
    char *output = MemPtrNew(OUTPUT_MAX);
    struct loaded_segment loaded[MAX_SEGMENTS]; MemSet(loaded, sizeof(loaded), 0);
    probe_entry_t entry = NULL; FormPtr form = NULL;
    Boolean stop = false, ready = false, shown = false;
    if (!output) { FrmAlert(1001); goto cleanup; }
    form = FrmInitForm(EXAMPLE_FORM);
    if (!form || !open_image(loaded, &entry) ||
        session_call(entry, PALMPY_CONSOLE_INIT, NULL, output)) {
        FrmAlert(1001); goto cleanup;
    }
    ready = true;
    UInt32 status = session_call(entry, PALMPY_CONSOLE_FILE,
        clock ? palmpy_clock_source : palmpy_snake_source, output);
    if (status) { if (status == 1) ready = false; FrmAlert(1001); goto cleanup; }
    FrmSetActiveForm(form);
    if (clock) {
        for (UInt16 id = EXAMPLE_UP; id <= EXAMPLE_RIGHT; ++id)
            FrmHideObject(form, FrmGetObjectIndex(form, id));
    }
    FrmDrawForm(form); shown = true;
    UInt32 interval = SysTicksPerSecond();
    if (!clock) interval /= 4;
    if (!interval) interval = 1;
    UInt32 next = TimGetTicks();
    UInt16 key = 0;
    EventType event;
    for (;;) {
        UInt32 now = TimGetTicks();
        if ((Int32)(now - next) >= 0) {
            char command[20];
            if (clock) {
                DateTimeType dt;
                TimSecondsToDateTime(TimGetSeconds(), &dt);
                StrCopy(command, "frame(00,00,00)");
                digit_pair(command + 6, dt.hour);
                digit_pair(command + 9, dt.minute);
                digit_pair(command + 12, dt.second);
            } else {
                StrCopy(command, "frame(0)");
                command[6] = '0' + key;
                key = 0;
            }
            status = session_call(entry, PALMPY_CONSOLE_EXEC, command, output);
            if (status) {
                if (status == 1) ready = false;
                show_output(output[0] ? output : "Example execution failed");
                break;
            }
            draw_example(output);
            next = TimGetTicks() + interval;
        }
        Int32 wait = (Int32)(next - TimGetTicks());
        EvtGetEvent(&event, wait > 0 ? wait : 0);
        if (event.eType == appStopEvent) { stop = true; break; }
        if (SysHandleEvent(&event)) continue;
        if (event.eType == ctlSelectEvent) {
            UInt16 id = event.data.ctlSelect.controlID;
            if (id == EXAMPLE_DONE) break;
            if (!clock && id >= EXAMPLE_UP && id <= EXAMPLE_RIGHT) {
                key = id - EXAMPLE_UP + 1;
                continue;
            }
        }
        FrmHandleEvent(form, &event);
    }
cleanup:
    if (ready) session_call(entry, PALMPY_CONSOLE_END, NULL, output);
    free_segments(loaded);
    if (form) { if (shown) FrmEraseForm(form); FrmDeleteForm(form); }
    if (output) MemPtrFree(output);
    FrmSetActiveForm(parent);
    if (!stop) FrmDrawForm(parent);
    return !stop;
}
