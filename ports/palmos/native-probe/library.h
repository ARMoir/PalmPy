/* Palm OS 3.x program browser. Never modify Memo Pad records.
 * Built-in examples retain their native cooperative frame runner.
 * Memo scripts use ordinary file-input execution. */
#define LIB_FORM 2400
#define LIB_LIST 2401
#define LIB_RUN 2402
#define LIB_VIEW 2403
#define LIB_DONE 2404
#define LIB_PREV 2405
#define LIB_NEXT 2406
#define LIB_EDIT 2407
#define CODE_FORM 2500
#define CODE_FIELD 2501
#define CODE_UP 2502
#define CODE_DOWN 2503
#define CODE_DONE 2504
#define LIB_MEMOS 6
#define LIB_ROWS (LIB_MEMOS + 2)
#define LIB_SOURCE_MAX 8192
#define LIB_TITLE_MAX 30

struct library_page {
    Char names[LIB_ROWS][LIB_TITLE_MAX + 1];
    Char *choices[LIB_ROWS];
    UInt32 ids[LIB_ROWS];
    UInt16 count;
    Boolean more;
};

/* A bounded, NUL-terminated memo with a first-line '# name.py' marker.
 * Exclude private, deleted and archived records regardless of OS privacy mode. */
static Boolean memo_record(DmOpenRef db, UInt16 index, UInt32 *uid,
        Char *title, Char *source) {
    UInt16 attr = 0;
    UInt32 id = 0;
    if (DmRecordInfo(db, index, &attr, &id, NULL) != errNone ||
        (attr & (dmRecAttrSecret | dmRecAttrDelete | dmRecAttrArchived))) return false;
    MemHandle record = DmQueryRecord(db, index);
    if (!record) return false;
    UInt32 size = MemHandleSize(record);
    if (size == 0 || size > LIB_SOURCE_MAX + 1UL) return false;
    const Char *raw = MemHandleLock(record);
    if (!raw) return false;
    Boolean valid = false;
    UInt16 len = 0, first = 0;
    while (len < size && raw[len] != '\0') ++len;
    if (len == size || len < 6 || raw[0] != '#' || raw[1] != ' ') goto unlock;
    while (first < len && raw[first] != '\n' && raw[first] != '\r') ++first;
    while (first > 2 && raw[first - 1] == ' ') --first;
    if (first < 6 || raw[first - 3] != '.' ||
        (raw[first - 2] != 'p' && raw[first - 2] != 'P') ||
        (raw[first - 1] != 'y' && raw[first - 1] != 'Y')) goto unlock;
    if (title) {
        UInt16 n = first - 2;
        if (n > LIB_TITLE_MAX) n = LIB_TITLE_MAX;
        MemMove(title, raw + 2, n);
        title[n] = '\0';
    }
    if (source) {
        /* Normalize CR and CRLF to Python newlines without changing the memo. */
        UInt16 out = 0;
        for (UInt16 i = 0; i < len; ++i) {
            if (raw[i] == '\r') {
                source[out++] = '\n';
                if (i + 1 < len && raw[i + 1] == '\n') ++i;
            } else source[out++] = raw[i];
        }
        source[out] = '\0';
    }
    if (uid) *uid = id;
    valid = true;
unlock:
    MemHandleUnlock(record);
    return valid;
}

static DmOpenRef open_memos(void) {
    return DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadOnly);
}

static void fill_library(struct library_page *page, UInt32 offset) {
    page->count = 2;
    page->more = false;
    StrCopy(page->names[0], "Clock (built-in)");
    StrCopy(page->names[1], "Snake (built-in)");
    for (UInt16 i = 0; i < LIB_ROWS; ++i) page->choices[i] = page->names[i];
    DmOpenRef db = open_memos();
    if (!db) return;
    UInt16 total = DmNumRecords(db);
    UInt32 seen = 0;
    Char title[LIB_TITLE_MAX + 1];
    for (UInt16 i = 0; i < total; ++i) {
        UInt32 uid;
        if (!memo_record(db, i, &uid, title, NULL)) continue;
        if (seen++ < offset) continue;
        if (page->count == LIB_ROWS) { page->more = true; break; }
        UInt16 n = page->count++;
        StrCopy(page->names[n], title);
        page->ids[n] = uid;
    }
    DmCloseDatabase(db);
}

static Char *read_memo(UInt32 uid) {
    Char *source = MemPtrNew(LIB_SOURCE_MAX + 1UL);
    if (!source) return NULL;
    DmOpenRef db = open_memos();
    UInt16 index = 0;
    Boolean valid = false;
    if (db) {
        if (DmFindRecordByID(db, uid, &index) == errNone)
            valid = memo_record(db, index, NULL, NULL, source);
        DmCloseDatabase(db);
    }
    if (!valid) { MemPtrFree(source); return NULL; }
    return source;
}

static Boolean view_program(FormPtr parent, const Char *source) {
    FormPtr form = FrmInitForm(CODE_FORM);
    if (!form) { FrmAlert(1001); return true; }
    FrmSetActiveForm(form);
    FieldPtr field = field_at(form, CODE_FIELD);
    FrmDrawForm(form);
    FldSetTextPtr(field, (Char *)source);
    FldRecalculateField(field, false);
    FldSetScrollPosition(field, 0);
    FldDrawField(field);
    Boolean stop = false;
    EventType event;
    for (;;) {
        EvtGetEvent(&event, evtWaitForever);
        if (event.eType == appStopEvent) { stop = true; break; }
        if (SysHandleEvent(&event)) continue;
        if (event.eType == ctlSelectEvent) {
            UInt16 id = event.data.ctlSelect.controlID;
            if (id == CODE_DONE) break;
            if (id == CODE_UP || id == CODE_DOWN) {
                scroll_field(field, id == CODE_UP ? winUp : winDown);
                continue;
            }
        }
        FrmHandleEvent(form, &event);
    }
    FldSetTextPtr(field, NULL);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    FrmSetActiveForm(parent);
    if (!stop) FrmDrawForm(parent);
    return !stop;
}

static void refresh_library(FormPtr form, ListPtr list,
        struct library_page *page, UInt32 offset) {
    LstEraseList(list);
    fill_library(page, offset);
    LstSetListChoices(list, page->choices, page->count);
    LstSetSelection(list, 0);
    if (offset) FrmShowObject(form, FrmGetObjectIndex(form, LIB_PREV));
    else FrmHideObject(form, FrmGetObjectIndex(form, LIB_PREV));
    if (page->more) FrmShowObject(form, FrmGetObjectIndex(form, LIB_NEXT));
    else FrmHideObject(form, FrmGetObjectIndex(form, LIB_NEXT));
    LstDrawList(list);
}

static Boolean palmpy_library(FormPtr parent, FieldPtr editor, Char *output) {
    FormPtr form = FrmInitForm(LIB_FORM);
    if (!form) { FrmAlert(1001); return true; }
    struct library_page *page = MemPtrNew(sizeof(*page));
    if (!page) { FrmDeleteForm(form); FrmAlert(1001); return true; }
    UInt32 offset = 0;
    Boolean stop = false;
    Char *edit_source = NULL;
    FrmSetActiveForm(form);
    ListPtr list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, LIB_LIST));
    fill_library(page, offset);
    LstSetListChoices(list, page->choices, page->count);
    LstSetSelection(list, 0);
    FrmDrawForm(form);
    refresh_library(form, list, page, offset);
    EventType event;
    for (;;) {
        EvtGetEvent(&event, evtWaitForever);
        if (event.eType == appStopEvent) { stop = true; break; }
        if (SysHandleEvent(&event)) continue;
        if (event.eType == ctlSelectEvent) {
            UInt16 id = event.data.ctlSelect.controlID;
            if (id == LIB_DONE) break;
            if (id == LIB_PREV || id == LIB_NEXT) {
                if (id == LIB_PREV && offset >= LIB_MEMOS) offset -= LIB_MEMOS;
                if (id == LIB_NEXT && page->more) offset += LIB_MEMOS;
                refresh_library(form, list, page, offset);
                continue;
            }
            if (id == LIB_RUN || id == LIB_VIEW || id == LIB_EDIT) {
                Int16 selected = LstGetSelection(list);
                if (selected < 0 || (UInt16)selected >= page->count) continue;
                Boolean builtin = selected < 2;
                if (id == LIB_RUN && builtin) {
                    if (!palmpy_example(form, selected == 0)) { stop = true; break; }
                    continue;
                }
                Char *memo = builtin ? NULL : read_memo(page->ids[selected]);
                const Char *source = builtin
                    ? (selected == 0 ? palmpy_clock_source : palmpy_snake_source)
                    : memo;
                if (!source) { FrmAlert(1001); continue; }
                if (id == LIB_EDIT) {
                    /* The cooperative examples require the native host, so
                     * only ordinary memo scripts are copied into the editor. */
                    if (builtin || StrLen(source) > EDIT_MAX) {
                        FrmAlert(1002);
                    } else {
                        edit_source = memo;
                        memo = NULL;
                    }
                } else if (id == LIB_VIEW) {
                    if (!view_program(form, source)) stop = true;
                } else {
                    run_source_output(source, output);
                }
                if (memo) MemPtrFree(memo);
                if (stop || edit_source) break;
                continue;
            }
        }
        FrmHandleEvent(form, &event);
    }
    /* Detach list choices before their backing storage is released. */
    LstSetListChoices(list, NULL, 0);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    MemPtrFree(page);
    FrmSetActiveForm(parent);
    if (!stop) {
        FrmDrawForm(parent);
        if (edit_source) {
            FldDelete(editor, 0, FldGetTextLength(editor));
            FldInsert(editor, edit_source, StrLen(edit_source));
            FrmSetFocus(parent, FrmGetObjectIndex(parent, EDIT_FIELD));
        }
    }
    if (edit_source) MemPtrFree(edit_source);
    return !stop;
}
