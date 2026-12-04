#define OUTPUT_FORM 2100
#define OUTPUT_FIELD 2101
#define OUTPUT_DONE 2102
#define OUTPUT_UP 2103
#define OUTPUT_DOWN 2104
#define OUTPUT_MAX 1024

static FieldPtr field_at(FormPtr form, UInt16 id) {
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void scroll_field(FieldPtr field, WinDirectionType direction) {
    if (FldScrollable(field, direction)) {
        FldScrollField(field, 5, direction);
    }
}

static void show_output(const char *text) {
    FormPtr parent = FrmGetActiveForm();
    FormPtr form = FrmInitForm(OUTPUT_FORM);
    if (!form) { FrmAlert(1001); return; }
    FrmSetActiveForm(form);
    FieldPtr field = field_at(form, OUTPUT_FIELD);
    FrmDrawForm(form);
    FldSetTextPtr(field, (Char *)text);
    FldRecalculateField(field, false);
    FldSetScrollPosition(field, 0);
    FldDrawField(field);
    EventType event;
    for (;;) {
        EvtGetEvent(&event, evtWaitForever);
        if (event.eType == appStopEvent) { EvtAddEventToQueue(&event); break; }
        if (SysHandleEvent(&event)) continue;
        if (event.eType == ctlSelectEvent) {
            UInt16 id = event.data.ctlSelect.controlID;
            if (id == OUTPUT_DONE) break;
            if (id == OUTPUT_UP || id == OUTPUT_DOWN) {
                scroll_field(field, id == OUTPUT_UP ? winUp : winDown);
                continue;
            }
        }
        FrmHandleEvent(form, &event);
    }
    FldSetTextPtr(field, NULL);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    FrmSetActiveForm(parent);
    FrmDrawForm(parent);
}

#include "console.h"
static void palmpy_editor(void) {
    palmpy_console();
}
