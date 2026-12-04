/* The text window and keyboard subset used by the portable examples. */
#include "../native-probe/payload.h"
#include "py/objstr.h"
#include "py/runtime.h"

typedef struct _palmpy_window_t {
    mp_obj_base_t base;
    int32_t delay_ms;
    bool open;
} palmpy_window_t;

static void screen_call(mp_obj_t self_in, uint32_t operation, uint32_t *args) {
    palmpy_window_t *self = MP_OBJ_TO_PTR(self_in);
    if (!self->open || palmpy_host_service(operation, args)) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("curses window operation failed"));
    }
}

static mp_obj_t window_addstr(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    size_t length;
    const char *text = mp_obj_str_get_data(args[3], &length);
    uint32_t values[] = {mp_obj_get_int(args[1]), mp_obj_get_int(args[2]), (uintptr_t)text, length};
    screen_call(args[0], PALMPY_HOST_SCREEN_DRAW, values);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(window_addstr_obj, 4, 4, window_addstr);

static mp_obj_t window_erase(mp_obj_t self) {
    screen_call(self, PALMPY_HOST_SCREEN_CLEAR, NULL);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(window_erase_obj, window_erase);

static mp_obj_t window_refresh(mp_obj_t self) {
    screen_call(self, PALMPY_HOST_SCREEN_REFRESH, NULL);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(window_refresh_obj, window_refresh);

static mp_obj_t window_timeout(mp_obj_t self_in, mp_obj_t timeout) {
    palmpy_window_t *self = MP_OBJ_TO_PTR(self_in);
    if (!self->open) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("curses window is closed"));
    }
    self->delay_ms = mp_obj_get_int(timeout);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(window_timeout_obj, window_timeout);

static mp_obj_t window_getch(mp_obj_t self_in) {
    palmpy_window_t *self = MP_OBJ_TO_PTR(self_in);
    uint32_t value = self->delay_ms;
    screen_call(self_in, PALMPY_HOST_SCREEN_GETCH, &value);
    return mp_obj_new_int((int32_t)value);
}
static MP_DEFINE_CONST_FUN_OBJ_1(window_getch_obj, window_getch);

static mp_obj_t window_keypad(mp_obj_t self, mp_obj_t enabled) {
    uint32_t value = mp_obj_is_true(enabled);
    screen_call(self, PALMPY_HOST_SCREEN_KEYPAD, &value);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(window_keypad_obj, window_keypad);

static mp_obj_t window_getmaxyx(mp_obj_t self) {
    uint32_t size[2];
    screen_call(self, PALMPY_HOST_SCREEN_SIZE, size);
    mp_obj_t values[] = {mp_obj_new_int(size[0]), mp_obj_new_int(size[1])};
    return mp_obj_new_tuple(MP_ARRAY_SIZE(values), values);
}
static MP_DEFINE_CONST_FUN_OBJ_1(window_getmaxyx_obj, window_getmaxyx);

static const mp_rom_map_elem_t window_locals_table[] = {
    {MP_ROM_QSTR(MP_QSTR_addstr), MP_ROM_PTR(&window_addstr_obj)},
    {MP_ROM_QSTR(MP_QSTR_erase), MP_ROM_PTR(&window_erase_obj)},
    {MP_ROM_QSTR(MP_QSTR_refresh), MP_ROM_PTR(&window_refresh_obj)},
    {MP_ROM_QSTR(MP_QSTR_timeout), MP_ROM_PTR(&window_timeout_obj)},
    {MP_ROM_QSTR(MP_QSTR_getch), MP_ROM_PTR(&window_getch_obj)},
    {MP_ROM_QSTR(MP_QSTR_keypad), MP_ROM_PTR(&window_keypad_obj)},
    {MP_ROM_QSTR(MP_QSTR_getmaxyx), MP_ROM_PTR(&window_getmaxyx_obj)},
};
static MP_DEFINE_CONST_DICT(window_locals, window_locals_table);
static MP_DEFINE_CONST_OBJ_TYPE(
    palmpy_window_type, MP_QSTR_window, MP_TYPE_FLAG_NONE,
    locals_dict, &window_locals
    );

static mp_obj_t palmpy_curses_wrapper(size_t n_args, const mp_obj_t *pos, mp_map_t *kw) {
    palmpy_window_t *window = mp_obj_malloc(palmpy_window_t, &palmpy_window_type);
    window->delay_ms = -1;

    // Marshal arguments before opening the screen, so an allocation cannot leave it open.
    const size_t n_kw = kw->used;
    mp_obj_t *args = m_new(mp_obj_t, n_args + 2 * n_kw);
    args[0] = MP_OBJ_FROM_PTR(window);
    for (size_t i = 1; i < n_args; ++i) {
        args[i] = pos[i];
    }
    size_t index = n_args;
    for (size_t i = 0; i < kw->alloc; ++i) {
        if (mp_map_slot_is_filled(kw, i)) {
            args[index++] = kw->table[i].key;
            args[index++] = kw->table[i].value;
        }
    }

    if (palmpy_host_service(PALMPY_HOST_SCREEN_OPEN, NULL)) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("could not open curses window"));
    }
    window->open = true;
    nlr_buf_t nlr;
    if (nlr_push(&nlr) == 0) {
        mp_obj_t result = mp_call_function_n_kw(pos[0], n_args, n_kw, args);
        nlr_pop();
        window->open = false;
        palmpy_host_service(PALMPY_HOST_SCREEN_CLOSE, NULL);
        return result;
    }
    window->open = false;
    palmpy_host_service(PALMPY_HOST_SCREEN_CLOSE, NULL);
    nlr_jump(nlr.ret_val);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(palmpy_curses_wrapper_obj, 1, palmpy_curses_wrapper);

static const mp_rom_map_elem_t curses_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_curses)},
    {MP_ROM_QSTR(MP_QSTR_wrapper), MP_ROM_PTR(&palmpy_curses_wrapper_obj)},
    {MP_ROM_QSTR(MP_QSTR_KEY_DOWN), MP_ROM_INT(PALMPY_KEY_DOWN)},
    {MP_ROM_QSTR(MP_QSTR_KEY_UP), MP_ROM_INT(PALMPY_KEY_UP)},
    {MP_ROM_QSTR(MP_QSTR_KEY_LEFT), MP_ROM_INT(PALMPY_KEY_LEFT)},
    {MP_ROM_QSTR(MP_QSTR_KEY_RIGHT), MP_ROM_INT(PALMPY_KEY_RIGHT)},
};
static MP_DEFINE_CONST_DICT(curses_globals, curses_globals_table);
const mp_obj_module_t palmpy_curses_module = {
    .base = {&mp_type_module},
    .globals = (mp_obj_dict_t *)&curses_globals,
};
MP_REGISTER_MODULE(MP_QSTR_curses, palmpy_curses_module);
