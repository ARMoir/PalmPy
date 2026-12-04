/* Included in the Palm-ABI launcher; no writable globals. */
#define EDIT_FORM 2000
#define EDIT_FIELD 2001
#define EDIT_RUN 2002
#define EDIT_CLEAR 2003
#define EDIT_OUTPUT 2004
#define EDIT_DONE 2005
#define EDIT_UP 2006
#define EDIT_DOWN 2007
#define EDIT_CONSOLE 2008
#define EDIT_CLOCK 2009
#define EDIT_SNAKE 2010
#define OUTPUT_FORM 2100
#define OUTPUT_FIELD 2101
#define OUTPUT_DONE 2102
#define OUTPUT_UP 2103
#define OUTPUT_DOWN 2104
#define EDIT_MAX 1024
#define OUTPUT_MAX 1024

static FieldPtr field_at(FormPtr form, UInt16 id) {
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void scroll_field(FieldPtr field, WinDirectionType direction) {
    if (FldScrollable(field, direction)) {
        FldScrollField(field, 5, direction);
    }
}

static Boolean output_event(EventPtr event) {
    if (event->eType == ctlSelectEvent) {
        UInt16 id = event->data.ctlSelect.controlID;
        if (id == OUTPUT_UP || id == OUTPUT_DOWN) {
            scroll_field(field_at(FrmGetActiveForm(), OUTPUT_FIELD), id == OUTPUT_UP ? winUp : winDown);
            return true;
        }
    }
    return false;
}

static void show_output(const char *text) {
    FormPtr form = FrmInitForm(OUTPUT_FORM);
    if (form == NULL) {
        FrmAlert(1001);
        return;
    }
    FieldPtr field = field_at(form, OUTPUT_FIELD);
    FldSetTextPtr(field, (Char *)text);
    FrmSetEventHandler(form, output_event);
    FrmDoDialog(form);
    FldSetTextPtr(field, NULL);
    FrmDeleteForm(form);
}

#include "console.h"
#include "examples_ui.h"
static void palmpy_editor(void) {
    char *output = MemPtrNew(OUTPUT_MAX);
    if (output == NULL) {
        FrmAlert(1001);
        return;
    }
    output[0] = '\0';
    FormPtr form = FrmInitForm(EDIT_FORM);
    if (form == NULL) {
        MemPtrFree(output);
        FrmAlert(1001);
        return;
    }
    FrmSetActiveForm(form);
    FieldPtr field = field_at(form, EDIT_FIELD);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, EDIT_FIELD));
    const char *example = "print('Hello from PalmPy!')\nprint(2+2)\n";
    FldInsert(field, example, StrLen(example));
    EventType event;
    for (;;) {
        EvtGetEvent(&event, evtWaitForever);
        if (event.eType == appStopEvent) {
            break;
        }
        if (SysHandleEvent(&event)) {
            continue;
        }
        if (event.eType == ctlSelectEvent) {
            UInt16 id = event.data.ctlSelect.controlID;
            if (id == EDIT_DONE) {
                break;
            }
            if (id == EDIT_CLEAR) {
                FldDelete(field, 0, FldGetTextLength(field));
                continue;
            }
            if (id == EDIT_UP || id == EDIT_DOWN) {
                scroll_field(field, id == EDIT_UP ? winUp : winDown);
                continue;
            }
            if (id == EDIT_CONSOLE) {
                if (!palmpy_console(form)) break;
                continue;
            }
            if (id == EDIT_CLOCK || id == EDIT_SNAKE) {
                if (!palmpy_example(form, id == EDIT_CLOCK)) break;
                continue;
            }
            if (id == EDIT_OUTPUT) {
                show_output(output);
                continue;
            }
            if (id == EDIT_RUN) {
                UInt16 length = FldGetTextLength(field);
                char *source = MemPtrNew((UInt32)length + 1);
                if (source == NULL) {
                    FrmAlert(1001);
                    continue;
                }
                if (length != 0) {
                    MemMove(source, FldGetTextPtr(field), length);
                }
                source[length] = '\0';
                struct palmpy_run_context context;
                context.source = source;
                context.text = output;
                context.capacity = OUTPUT_MAX;
                context.length = 0;
                context.truncated = 0;
                context.mode = 0;
                output[0] = '\0';
                Boolean passed = run_image(output_callback, &context);
                MemPtrFree(source);
                if (context.truncated) {
                    const char *notice = "\n[output truncated]";
                    UInt16 n = StrLen(notice);
                    MemMove(output + OUTPUT_MAX - 1 - n, notice, n);
                    output[OUTPUT_MAX - 1] = '\0';
                } else if (context.length == 0) {
                    StrCopy(output, passed ? "(no output)" : "Interpreter startup failed");
                }
                show_output(output);
                continue;
            }
        }
        FrmHandleEvent(form, &event);
    }
    FrmEraseForm(form);
    FrmDeleteForm(form);
    MemPtrFree(output);
}
