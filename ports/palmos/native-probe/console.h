/* Persistent interpreter; relocated banks stay allocated until Done or Reset. */
#define CONSOLE_FORM 2200
#define CONSOLE_INPUT 2202
#define CONSOLE_EXEC 2203
#define CONSOLE_RESET 2204
#define CONSOLE_DONE 2205
#define CONSOLE_UP 2206
#define CONSOLE_DOWN 2207
#define CONSOLE_HELP 2208
#define CONSOLE_LOAD 2209
#define CONSOLE_CAP 4096
#define COMMAND_CAP 512
static UInt32 session_call(probe_entry_t entry, UInt32 mode, const char *source, char *output) {
    struct palmpy_run_context ctx;
    ctx.source = source; ctx.text = output; ctx.capacity = OUTPUT_MAX;
    ctx.length = 0; ctx.truncated = 0; ctx.mode = mode; ctx.host_call = host_call;
    output[0] = '\0';
    UInt32 status = call_status(entry, output_callback, &ctx);
    if (ctx.truncated) {
        const char *note = "\n[output truncated]\n";
        UInt16 n = StrLen(note);
        MemMove(output + OUTPUT_MAX - 1 - n, note, n);
        output[OUTPUT_MAX - 1] = '\0';
    }
    return status;
}
static void log_append(char *log, const char *text) {
    UInt16 old = StrLen(log), n = StrLen(text);
    if (n >= CONSOLE_CAP) { text += n - (CONSOLE_CAP - 1); n = CONSOLE_CAP - 1; old = 0; }
    if ((UInt32)old + n >= CONSOLE_CAP) {
        UInt16 drop = old + n - (CONSOLE_CAP - 1);
        MemMove(log, log + drop, old - drop); old -= drop;
    }
    MemMove(log + old, text, n); log[old + n] = '\0';
}
/* Render the transcript ourselves so that the editable Palm field can follow
 * the actual prompt. Only the current command is editable. */
#define LOG_X 2
#define LOG_Y 15
#define LOG_WIDTH 141
#define LOG_BOTTOM 107

static UInt16 next_line(const Char *p, UInt16 *draw) {
    UInt16 n = 0;
    Coord width = 0;
    while (p[n] && p[n] != '\n' && p[n] != '\r') {
        Coord w = FntCharWidth(p[n]);
        if (n && width + w > LOG_WIDTH) break;
        width += w;
        ++n;
    }
    *draw = n;
    if (p[n] == '\n' || p[n] == '\r') {
        if (p[n] == '\r' && p[n + 1] == '\n') return n + 2;
        return n + 1;
    }
    return n;
}

static UInt16 count_lines(const Char *p) {
    UInt16 lines = 0, draw;
    while (*p) {
        UInt16 step = next_line(p, &draw);
        if (!step) break;
        p += step;
        ++lines;
    }
    return lines;
}

static void redraw_console(FormPtr form, FieldPtr input, const Char *log, UInt16 back) {
    UInt16 index = FrmGetObjectIndex(form, CONSOLE_INPUT);
    FrmSetFocus(form, noFocus);
    FldEraseField(input);
    FontID old = FntSetFont(stdFont);
    Coord line = FntLineHeight();
    UInt16 visible = (LOG_BOTTOM - LOG_Y) / line;
    UInt16 total = count_lines(log);
    if (back > total) back = total;
    UInt16 end = total - back;
    UInt16 first = end > visible ? end - visible : 0;
    RectangleType region;
    RctSetRectangle(&region, LOG_X, LOG_Y, LOG_WIDTH, 128);
    WinEraseRectangle(&region, 0);
    const Char *p = log;
    Coord y = LOG_Y;
    for (UInt16 i = 0; i < end && *p; ++i) {
        UInt16 draw;
        UInt16 step = next_line(p, &draw);
        if (!step) break;
        if (i >= first) {
            if (draw) WinDrawChars(p, draw, LOG_X, y);
            y += line;
        }
        p += step;
    }
    if (back) {
        FrmHideObject(form, index);
        WinDrawChars("[scroll down to prompt]", 23, LOG_X, y);
    } else {
        const Char *prompt = ">>> ";
        Coord prompt_width = FntCharsWidth(prompt, 4);
        WinDrawChars(prompt, 4, LOG_X, y);
        RectangleType bounds;
        RctSetRectangle(&bounds, LOG_X + prompt_width, y,
            LOG_WIDTH - prompt_width, 3 * line);
        FldSetBounds(input, &bounds);
        FrmShowObject(form, index);
        FldDrawField(input);
        FrmSetFocus(form, index);
    }
    FntSetFont(old);
}

static void console_banner(char *log) {
    log[0] = '\0';
    log_append(log, "PalmPy (MicroPython 1.29.0)\nPython 3 for Palm OS\nType help() for help.\n");
}

#include "examples_ui.h"
#include "library.h"

static Boolean start_console_vm(struct loaded_segment *loaded, probe_entry_t *entry, char *output) {
    MemSet(loaded, MAX_SEGMENTS * sizeof(*loaded), 0);
    *entry = NULL;
    if (!open_image(loaded, entry) ||
        session_call(*entry, PALMPY_CONSOLE_INIT, NULL, output)) {
        free_segments(loaded);
        return false;
    }
    return true;
}

static void append_result(char *log, const char *output) {
    log_append(log, output);
    UInt16 n = StrLen(output);
    if (n && output[n - 1] != '\n') log_append(log, "\n");
}

static void palmpy_console(void) {
    char *log = MemPtrNew(CONSOLE_CAP), *output = MemPtrNew(OUTPUT_MAX);
    char *source = MemPtrNew(COMMAND_CAP + 1);
    struct loaded_segment loaded[MAX_SEGMENTS]; MemSet(loaded, sizeof(loaded), 0);
    probe_entry_t entry = NULL;
    FormPtr form = NULL;
    Boolean ready = false, shown = false;
    UInt16 back = 0;
    if (!log || !output || !source) { FrmAlert(1001); goto cleanup; }
    form = FrmInitForm(CONSOLE_FORM);
    if (!form || !start_console_vm(loaded, &entry, output)) {
        FrmAlert(1001); goto cleanup;
    }
    ready = true; console_banner(log);
    FrmSetActiveForm(form);
    FieldPtr input = field_at(form, CONSOLE_INPUT);
    FrmDrawForm(form); shown = true;
    redraw_console(form, input, log, back);
    EventType event;
    for (;;) {
        EvtGetEvent(&event, evtWaitForever);
        if (event.eType == appStopEvent) break;
        if (SysHandleEvent(&event)) continue;
        if (event.eType == frmUpdateEvent) {
            FrmDrawForm(form);
            redraw_console(form, input, log, back);
            continue;
        }
        if (event.eType == ctlSelectEvent) {
            UInt16 id = event.data.ctlSelect.controlID;
            if (id == CONSOLE_DONE) break;
            if (id == CONSOLE_UP || id == CONSOLE_DOWN) {
                UInt16 total = count_lines(log);
                if (id == CONSOLE_UP) {
                    if (back + 1 < total) ++back;
                } else if (back) --back;
                redraw_console(form, input, log, back);
                continue;
            }
            if (id == CONSOLE_RESET) {
                if (ready) session_call(entry, PALMPY_CONSOLE_END, NULL, output);
                ready = false; free_segments(loaded);
                if (!start_console_vm(loaded, &entry, output)) { FrmAlert(1001); break; }
                ready = true; console_banner(log); back = 0;
                FldDelete(input, 0, FldGetTextLength(input));
                redraw_console(form, input, log, back);
                continue;
            }
            if (id == CONSOLE_LOAD) {
                struct library_selection selection;
                if (!palmpy_library(form, &selection)) break;
                back = 0;
                if (selection.builtin) {
                    /* Built-ins still use their cooperative host loop. Release
                     * the old VM first rather than allocate a second interpreter. */
                    session_call(entry, PALMPY_CONSOLE_END, NULL, output);
                    ready = false; free_segments(loaded);
                    Boolean resume = palmpy_example(form, selection.builtin == 1);
                    if (!resume) break;
                    if (!start_console_vm(loaded, &entry, output)) { FrmAlert(1001); break; }
                    ready = true;
                    log_append(log, "[Example closed; Python session reset]\n");
                } else if (selection.source) {
                    log_append(log, ">>> Run: "); log_append(log, selection.name); log_append(log, "\n");
                    UInt32 result = session_call(entry, PALMPY_CONSOLE_FILE, selection.source, output);
                    MemPtrFree(selection.source);
                    append_result(log, output);
                    if (result == 1) { ready = false; FrmAlert(1001); break; }
                }
                redraw_console(form, input, log, back);
                continue;
            }
            if (id == CONSOLE_HELP) {
                log_append(log, ">>> help()\n");
                UInt32 result = session_call(entry, PALMPY_CONSOLE_EXEC, "help()", output);
                append_result(log, output);
                if (result == 1) { ready = false; FrmAlert(1001); break; }
                back = 0; redraw_console(form, input, log, back); continue;
            }
            if (id == CONSOLE_EXEC) {
                UInt16 n = FldGetTextLength(input);
                if (!n) { back = 0; redraw_console(form, input, log, back); continue; }
                if (n > COMMAND_CAP) n = COMMAND_CAP;
                MemMove(source, FldGetTextPtr(input), n); source[n] = '\0';
                if (StrCompare(source, "exit()") == 0 || StrCompare(source, "quit()") == 0) break;
                log_append(log, ">>> "); log_append(log, source); log_append(log, "\n");
                UInt32 result = session_call(entry, PALMPY_CONSOLE_EXEC, source, output);
                append_result(log, output);
                FldDelete(input, 0, FldGetTextLength(input));
                if (result == 1) { ready = false; FrmAlert(1001); break; }
                back = 0; redraw_console(form, input, log, back); continue;
            }
        }
        FrmHandleEvent(form, &event);
    }
cleanup:
    if (ready) session_call(entry, PALMPY_CONSOLE_END, NULL, output);
    free_segments(loaded);
    if (form) {
        if (shown) FrmEraseForm(form);
        FrmSetActiveForm(NULL);
        FrmDeleteForm(form);
    }
    if (source) MemPtrFree(source);
    if (output) MemPtrFree(output);
    if (log) MemPtrFree(log);
}
