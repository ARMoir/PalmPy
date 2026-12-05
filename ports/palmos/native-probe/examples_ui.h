/* A cell-based Palm console for Python's curses screen operations. */
#include "menu_actions.h"
#define SCREEN_FORM 2300
#define SCREEN_UP 2301
#define SCREEN_RIGHT 2304
#define SCREEN_DONE 2305
#define SCREEN_TOP 15
#define SCREEN_WIDTH 160
#define SCREEN_HEIGHT 129
#define SCREEN_ROWS 14
#define SCREEN_COLS 22

struct palmpy_screen {
    FormPtr parent;
    FormPtr form;
    WinHandle window;
    ControlPtr stop_control;
    const Char *exec_label;
    UInt16 stop_index;
    RectangleType stop_bounds;
    UInt32 show_stop_at;
    UInt32 next_poll_at;
    UInt16 poll_ticks;
    Boolean stop_visible;
    Boolean keypad;
    Boolean stopped;
    EventType stop_event;
};

static void palmpy_screen_close(struct palmpy_screen *screen) {
    if (screen->window) {
        WinDeleteWindow(screen->window, false);
        screen->window = NULL;
    }
    if (screen->form) {
        FrmEraseForm(screen->form);
        FrmDeleteForm(screen->form);
        screen->form = NULL;
        FrmSetActiveForm(screen->parent);
        if (!screen->stopped && screen->parent) {
            FrmDrawForm(screen->parent);
        }
    }
}

static void screen_hide_arrows(FormPtr form) {
    for (UInt16 id = SCREEN_UP; id <= SCREEN_RIGHT; ++id) {
        FrmHideObject(form, FrmGetObjectIndex(form, id));
    }
}

static Boolean screen_open(struct palmpy_screen *screen) {
    if (screen->form) {
        return false;
    }
    FormPtr form = FrmInitForm(SCREEN_FORM);
    if (!form) {
        return false;
    }
    UInt16 error;
    WinHandle window = WinCreateOffscreenWindow(SCREEN_WIDTH, SCREEN_HEIGHT, screenFormat, &error);
    if (!window) {
        FrmDeleteForm(form);
        return false;
    }
    screen->form = form;
    screen->window = window;
    screen->keypad = false;
    FrmSetActiveForm(form);
    screen_hide_arrows(form);
    FrmDrawForm(form);
    WinHandle previous = WinSetDrawWindow(window);
    WinEraseWindow();
    WinSetDrawWindow(previous);
    return true;
}

static void screen_refresh(const struct palmpy_screen *screen) {
    /* Never overwrite the system menu or another active overlay. */
    if (WinGetActiveWindow() != FrmGetWindowHandle(screen->form)) return;
    RectangleType region;
    RctSetRectangle(&region, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    WinCopyRectangle(screen->window, FrmGetWindowHandle(screen->form), &region, 0, SCREEN_TOP, winPaint);
}

static uint32_t screen_draw(const struct palmpy_screen *screen, const uint32_t *args) {
    if (args[0] >= SCREEN_ROWS || args[1] >= SCREEN_COLS) {
        return 1;
    }
    Coord y = 1 + (Coord)args[0] * 9;
    Coord col = (Coord)args[1];
    UInt16 room = SCREEN_COLS - col;
    UInt16 count = args[3] < room ? (UInt16)args[3] : room;
    const Char *text = (const Char *)(uintptr_t)args[2];
    WinHandle previous_window = WinSetDrawWindow(screen->window);
    FontID previous_font = FntSetFont(stdFont);
    for (UInt16 i = 0; i < count; ++i) {
        Coord x = 3 + (col + i) * 7;
        WinDrawChars(text + i, 1, x, y);
    }
    FntSetFont(previous_font);
    WinSetDrawWindow(previous_window);
    return 0;
}

/* Round the sub-second delay up to a Palm timer tick. Event waits longer
 * than a second use several slices so the calculation stays bounded. */
static UInt16 screen_ticks(UInt16 millis, UInt16 rate) {
    if (millis == 1000) {
        return rate;
    }
    UInt16 ticks = 0;
    UInt32 remainder = 0;
    while (millis-- != 0) {
        remainder += rate;
        while (remainder >= 1000) {
            remainder -= 1000;
            ++ticks;
        }
    }
    return ticks + (remainder != 0);
}

#include "screen_keys.h"

static Int32 screen_getch(struct palmpy_screen *screen, Int32 remaining) {
    if (screen->stopped) {
        return 'q';
    }
    UInt16 rate = SysTicksPerSecond();
    UInt16 slice = remaining > 1000 ? 1000 : (remaining > 0 ? (UInt16)remaining : 0);
    UInt32 deadline = TimGetTicks() + screen_ticks(slice, rate);
    Boolean was_obscured = false;
    for (;;) {
        EventType event;
        Boolean obscured = WinGetActiveWindow() != FrmGetWindowHandle(screen->form);
        if (was_obscured && !obscured) deadline = TimGetTicks() + screen_ticks(slice, rate);
        was_obscured = obscured;
        Int32 wait = (Int32)(deadline - TimGetTicks());
        EvtGetEvent(&event, obscured || remaining < 0 ? evtWaitForever : (wait > 0 ? wait : 0));
        if (event.eType == nilEvent) {
            if (remaining < 0 || WinGetActiveWindow() != FrmGetWindowHandle(screen->form)) {
                continue;
            }
            if (remaining <= slice) {
                return -1;
            }
            remaining -= slice;
            slice = remaining > 1000 ? 1000 : (UInt16)remaining;
            deadline += screen_ticks(slice, rate);
            continue;
        }
        if (event.eType == appStopEvent) {
            MemMove(&screen->stop_event, &event, sizeof(event));
            screen->stopped = true;
            return 'q';
        }
        if (event.eType == keyDownEvent && !obscured &&
                event.data.keyDown.chr != vchrMenu && event.data.keyDown.chr != vchrCommand) {
            Int32 key;
            /* Capture game directions before the OS handles app-launch keys. */
            if (screen_key_event(screen->keypad, event.data.keyDown.chr,
                    event.data.keyDown.modifiers, &key)) {
                return key;
            }
        }
        if (SysHandleEvent(&event)) {
            continue;
        }
        if (palmpy_menu_event(&event)) continue;
        UInt16 id = palmpy_action_id(&event, SCREEN_FORM);
        if (id) {
            if (id == SCREEN_DONE) {
                return 'q';
            }
            if (screen->keypad && id >= SCREEN_UP && id <= SCREEN_RIGHT) {
                switch (id) {
                    case SCREEN_UP: return PALMPY_KEY_UP;
                    case SCREEN_UP + 1: return PALMPY_KEY_DOWN;
                    case SCREEN_UP + 2: return PALMPY_KEY_LEFT;
                    case SCREEN_RIGHT: return PALMPY_KEY_RIGHT;
                }
            }
        }
        if (event.eType == frmUpdateEvent) {
            if (WinGetActiveWindow() == FrmGetWindowHandle(screen->form)) {
                FrmDrawForm(screen->form);
                screen_refresh(screen);
            }
        } else {
            FrmHandleEvent(screen->form, &event);
        }
    }
}

static uint32_t palmpy_screen_call(void *context, uint32_t op, uint32_t *args) {
    struct palmpy_screen *screen = context;
    if (!screen) {
        return 1;
    }
    if (op == PALMPY_HOST_SCREEN_OPEN) {
        return screen_open(screen) ? 0 : 1;
    }
    if (op == PALMPY_HOST_SCREEN_CLOSE) {
        palmpy_screen_close(screen);
        return 0;
    }
    if (!screen->form) {
        return 1;
    }
    switch (op) {
        case PALMPY_HOST_SCREEN_DRAW:
            return screen_draw(screen, args);
        case PALMPY_HOST_SCREEN_CLEAR: {
            WinHandle previous = WinSetDrawWindow(screen->window);
            WinEraseWindow();
            WinSetDrawWindow(previous);
            return 0;
        }
        case PALMPY_HOST_SCREEN_REFRESH:
            screen_refresh(screen);
            return 0;
        case PALMPY_HOST_SCREEN_GETCH:
            args[0] = (uint32_t)screen_getch(screen, (Int32)args[0]);
            return 0;
        case PALMPY_HOST_SCREEN_KEYPAD:
            screen->keypad = args[0] != 0;
            if (screen->keypad) {
                for (UInt16 id = SCREEN_UP; id <= SCREEN_RIGHT; ++id) {
                    FrmShowObject(screen->form, FrmGetObjectIndex(screen->form, id));
                }
            } else {
                screen_hide_arrows(screen->form);
            }
            return 0;
        case PALMPY_HOST_SCREEN_SIZE:
            args[0] = SCREEN_ROWS;
            args[1] = SCREEN_COLS;
            return 0;
    }
    return 1;
}
