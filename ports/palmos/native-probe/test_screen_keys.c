/* Host-side test of the production event classifier (Palm SDK key values). */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include "payload.h"
typedef bool Boolean;
typedef uint16_t WChar;
typedef uint16_t UInt16;
typedef int32_t Int32;
#define commandKeyMask 0x0008
#define vchrPageUp 0x000b
#define vchrPageDown 0x000c
#define chrLeftArrow 0x001c
#define chrRightArrow 0x001d
#define vchrRockerUp 0x0132
#define vchrRockerDown 0x0133
#define vchrRockerLeft 0x0134
#define vchrRockerRight 0x0135
#define vchrHardKeyMin 0x0200
#define vchrHardKeyMax 0x02ff
#define vchrHard1 0x0204
#define vchrHard2 0x0205
#define vchrHard3 0x0206
#define vchrHard4 0x0207
#define vchrHardPower 0x0208
#include "screen_keys.h"

static void expect(Boolean keypad, WChar ch, UInt16 modifiers, Int32 wanted) {
    Int32 key = -1;
    assert(screen_key_event(keypad, ch, modifiers, &key));
    assert(key == wanted);
}

int main(void) {
    Int32 key = -1;
    for (unsigned int i = 0; i < 2; ++i) {
        UInt16 mods = i ? commandKeyMask : 0;
        expect(true, vchrHard2, mods, PALMPY_KEY_LEFT);
        expect(true, vchrHard3, mods, PALMPY_KEY_RIGHT);
        expect(true, vchrPageUp, mods, PALMPY_KEY_UP);
        expect(true, vchrPageDown, mods, PALMPY_KEY_DOWN);
        expect(true, vchrRockerLeft, mods, PALMPY_KEY_LEFT);
        expect(true, vchrRockerRight, mods, PALMPY_KEY_RIGHT);
        expect(true, chrLeftArrow, mods, PALMPY_KEY_LEFT);
        expect(true, chrRightArrow, mods, PALMPY_KEY_RIGHT);
        assert(!screen_key_event(false, vchrHard2, mods, &key));
        assert(!screen_key_event(false, vchrHard3, mods, &key));
        assert(!screen_key_event(true, vchrHard1, mods, &key));
        assert(!screen_key_event(true, vchrHard4, mods, &key));
        assert(!screen_key_event(true, vchrHardPower, mods, &key));
    }
    expect(false, vchrPageUp, commandKeyMask, vchrPageUp);
    expect(true, 'q', 0, 'q');
    assert(!screen_key_event(true, 'a', commandKeyMask, &key));
    return 0;
}
