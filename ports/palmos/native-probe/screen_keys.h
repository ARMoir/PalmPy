/* Palm key event classification, shared with the host regression.
 * A true return consumes the event BEFORE SysHandleEvent can launch an app.
 * Only capture the two application buttons adjacent to the rocker while a
 * curses window has keypad enabled; other system shortcuts remain normal. */
#ifndef PALMPY_SCREEN_KEYS_H
#define PALMPY_SCREEN_KEYS_H

static Boolean screen_key_event(Boolean keypad, WChar ch, UInt16 modifiers, Int32 *key) {
    if (keypad) {
        switch (ch) {
            case vchrPageUp:
            case vchrRockerUp:
                *key = PALMPY_KEY_UP;
                return true;
            case vchrPageDown:
            case vchrRockerDown:
                *key = PALMPY_KEY_DOWN;
                return true;
            case vchrHard2: /* Phone Book, immediately left of rocker */
            case chrLeftArrow:
            case vchrRockerLeft:
                *key = PALMPY_KEY_LEFT;
                return true;
            case vchrHard3: /* To Do, immediately right of rocker */
            case chrRightArrow:
            case vchrRockerRight:
                *key = PALMPY_KEY_RIGHT;
                return true;
        }
    }
    /* Preserve the existing raw page/rocker events in non-keypad mode.
     * Hardware application keys not captured above must reach Palm OS. */
    if (ch >= vchrHardKeyMin && ch <= vchrHardKeyMax) return false;
    if (!(modifiers & commandKeyMask) || ch == vchrPageUp || ch == vchrPageDown ||
            (ch >= vchrRockerUp && ch <= vchrRockerRight)) {
        *key = ch;
        return true;
    }
    return false;
}
#endif
