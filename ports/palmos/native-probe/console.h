/* Persistent interpreter; relocated banks stay allocated until Done or Reset. */
#define CONSOLE_FORM 2200
#define CONSOLE_LOG 2201
#define CONSOLE_INPUT 2202
#define CONSOLE_EXEC 2203
#define CONSOLE_RESET 2204
#define CONSOLE_DONE 2205
#define CONSOLE_UP 2206
#define CONSOLE_DOWN 2207
#define CONSOLE_HELP 2208
#define CONSOLE_CAP 2048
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
static void redraw_log(FieldPtr field, char *log) {
    // Rebind even when the backing buffer address has not changed; Palm OS
    // caches the length and wrapped lines for a read-only field.
    FldEraseField(field);
    FldSetTextPtr(field, NULL);
    FldSetTextPtr(field, log);
    FldRecalculateField(field, false);
    FldSetScrollPosition(field, 0);
    FldDrawField(field);
    for (UInt16 i = 0; i < CONSOLE_CAP && FldScrollable(field, winDown); ++i)
        FldScrollField(field, 1, winDown);
}
static void console_banner(char *log) {
    log[0] = '\0';
    log_append(log, "PalmPy (MicroPython 1.29.0)\nPython 3 for Palm OS\nType help() for help,\nexit() to quit.\n>>> ");
}
static Boolean palmpy_console(FormPtr parent) {
    char *log = MemPtrNew(CONSOLE_CAP), *output = MemPtrNew(OUTPUT_MAX);
    char *source = MemPtrNew(COMMAND_CAP + 1);
    struct loaded_segment loaded[MAX_SEGMENTS]; MemSet(loaded, sizeof(loaded), 0);
    probe_entry_t entry = NULL; FormPtr form = NULL;
    Boolean stop = false, ready = false, shown = false;
    if (!log || !output || !source) { FrmAlert(1001); goto cleanup; }
    form = FrmInitForm(CONSOLE_FORM);
    if (!form || !open_image(loaded, &entry) ||
        session_call(entry, PALMPY_CONSOLE_INIT, NULL, output)) {
        FrmAlert(1001); goto cleanup;
    }
    ready = true; console_banner(log);
    FrmSetActiveForm(form);
    FieldPtr history = field_at(form, CONSOLE_LOG), input = field_at(form, CONSOLE_INPUT);
    FrmDrawForm(form); shown = true;
    redraw_log(history, log);
    FrmSetFocus(form, FrmGetObjectIndex(form, CONSOLE_INPUT));
    EventType event;
    for (;;) {
        EvtGetEvent(&event, evtWaitForever);
        if (event.eType == appStopEvent) { stop = true; break; }
        if (SysHandleEvent(&event)) continue;
        if (event.eType == ctlSelectEvent) {
            UInt16 id = event.data.ctlSelect.controlID;
            if (id == CONSOLE_DONE) break;
            if (id == CONSOLE_UP || id == CONSOLE_DOWN) {
                scroll_field(history, id == CONSOLE_UP ? winUp : winDown); continue;
            }
            if (id == CONSOLE_RESET) {
                if (ready) session_call(entry, PALMPY_CONSOLE_END, NULL, output);
                ready = false; free_segments(loaded); MemSet(loaded, sizeof(loaded), 0);
                entry = NULL;
                if (!open_image(loaded, &entry) || session_call(entry, PALMPY_CONSOLE_INIT, NULL, output)) {
                    FrmAlert(1001); break;
                }
                ready = true; console_banner(log);
                FldDelete(input, 0, FldGetTextLength(input)); redraw_log(history, log); continue;
            }
            if (id == CONSOLE_HELP) {
                log_append(log, "help()\n");
                UInt32 result = session_call(entry, PALMPY_CONSOLE_EXEC, "help()", output);
                log_append(log, output);
                if (result == 1) { ready = false; FrmAlert(1001); break; }
                log_append(log, ">>> "); redraw_log(history, log);
                FrmSetFocus(form, FrmGetObjectIndex(form, CONSOLE_INPUT)); continue;
            }
            if (id == CONSOLE_EXEC) {
                UInt16 n = FldGetTextLength(input);
                if (!n) continue;
                if (n > COMMAND_CAP) n = COMMAND_CAP;
                MemMove(source, FldGetTextPtr(input), n); source[n] = '\0';
                if (StrCompare(source, "exit()") == 0 || StrCompare(source, "quit()") == 0) break;
                log_append(log, source); log_append(log, "\n");
                UInt32 result = session_call(entry, PALMPY_CONSOLE_EXEC, source, output);
                log_append(log, output); FldDelete(input, 0, FldGetTextLength(input));
                if (result == 1) { ready = false; FrmAlert(1001); break; }
                if (output[0] && output[StrLen(output)-1] != '\n') log_append(log, "\n");
                log_append(log, ">>> "); redraw_log(history, log);
                FrmSetFocus(form, FrmGetObjectIndex(form, CONSOLE_INPUT)); continue;
            }
        }
        FrmHandleEvent(form, &event);
    }
cleanup:
    if (ready) session_call(entry, PALMPY_CONSOLE_END, NULL, output);
    free_segments(loaded);
    if (form) {
        if (shown) { FldSetTextPtr(field_at(form, CONSOLE_LOG), NULL); FrmEraseForm(form); }
        FrmDeleteForm(form);
    }
    if (source) MemPtrFree(source);
    if (output) MemPtrFree(output);
    if (log) MemPtrFree(log);
    FrmSetActiveForm(parent);
    if (!stop) FrmDrawForm(parent);
    return !stop;
}
