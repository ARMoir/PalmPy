#define OUTPUT_MAX 1024

static FieldPtr field_at(FormPtr form, UInt16 id) {
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void scroll_field(FieldPtr field, WinDirectionType direction) {
    if (FldScrollable(field, direction)) {
        FldScrollField(field, 5, direction);
    }
}

#include "console.h"
static void palmpy_editor(void) {
    palmpy_console();
}
