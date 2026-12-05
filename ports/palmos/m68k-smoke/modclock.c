/* PalmPy built-in datetime subset, adapted from PY86.
 * MIT license. No Python source shim required.
 * Supports datetime.datetime.now() and the constructor/fields used by
 * PythonClock, without depending on a host platform's calendar library.
 */
#include <stdint.h>
#include "../native-probe/payload.h"
#include "py/runtime.h"
#include "py/mperrno.h"

/* Native fixed-size fields avoid a Python class/dict allocation per refresh. */
typedef struct _palmpy_datetime_t {
    mp_obj_base_t base;
    mp_int_t year, month, day, hour, minute, second, microsecond;
} palmpy_datetime_t;

static int palmpy_month_days(int year, int month) {
    static const unsigned char days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int leap;
    if (month < 1 || month > 12) {
        mp_raise_ValueError(MP_ERROR_TEXT("month must be in 1..12"));
    }
    leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return days[month - 1] + (month == 2 && leap);
}

static mp_obj_t palmpy_datetime_create(const mp_obj_type_t *type, mp_int_t year,
    mp_int_t month, mp_int_t day, mp_int_t hour, mp_int_t minute,
    mp_int_t second, mp_int_t microsecond) {
    palmpy_datetime_t *obj;
    if (year < 1 || year > 9999) {
        mp_raise_ValueError(MP_ERROR_TEXT("year must be in 1..9999"));
    }
    int max_day = palmpy_month_days((int)year, (int)month);
    if (day < 1 || day > max_day) {
        mp_raise_ValueError(MP_ERROR_TEXT("day is out of range for month"));
    }
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
        second < 0 || second > 59 || microsecond < 0 || microsecond > 999999) {
        mp_raise_ValueError(MP_ERROR_TEXT("time component out of range"));
    }
    obj = mp_obj_malloc(palmpy_datetime_t, type);
    obj->year = year;
    obj->month = month;
    obj->day = day;
    obj->hour = hour;
    obj->minute = minute;
    obj->second = second;
    obj->microsecond = microsecond;
    return MP_OBJ_FROM_PTR(obj);
}

static mp_obj_t palmpy_datetime_make_new(const mp_obj_type_t *type,
    size_t n_args, size_t n_kw, const mp_obj_t *all_args) {
    enum { ARG_year, ARG_month, ARG_day, ARG_hour, ARG_minute, ARG_second, ARG_microsecond };
    static const mp_arg_t allowed[] = {
        { MP_QSTR_year, MP_ARG_REQUIRED | MP_ARG_INT, {.u_int = 0} },
        { MP_QSTR_month, MP_ARG_REQUIRED | MP_ARG_INT, {.u_int = 0} },
        { MP_QSTR_day, MP_ARG_REQUIRED | MP_ARG_INT, {.u_int = 0} },
        { MP_QSTR_hour, MP_ARG_INT, {.u_int = 0} },
        { MP_QSTR_minute, MP_ARG_INT, {.u_int = 0} },
        { MP_QSTR_second, MP_ARG_INT, {.u_int = 0} },
        { MP_QSTR_microsecond, MP_ARG_INT, {.u_int = 0} },
    };
    mp_arg_val_t a[MP_ARRAY_SIZE(allowed)];
    mp_arg_parse_all_kw_array(n_args, n_kw, all_args,
        MP_ARRAY_SIZE(allowed), allowed, a);
    return palmpy_datetime_create(type, a[ARG_year].u_int, a[ARG_month].u_int,
        a[ARG_day].u_int, a[ARG_hour].u_int, a[ARG_minute].u_int,
        a[ARG_second].u_int, a[ARG_microsecond].u_int);
}

static mp_obj_t palmpy_datetime_now(mp_obj_t cls) {
    uint32_t values[7];
    if (palmpy_host_service(PALMPY_HOST_LOCALTIME, values)) {
        mp_raise_OSError(MP_EIO);
    }
    return palmpy_datetime_create(MP_OBJ_TO_PTR(cls), values[0], values[1],
        values[2], values[3], values[4], values[5], 0);
}
static MP_DEFINE_CONST_FUN_OBJ_1(palmpy_datetime_now_fun_obj, palmpy_datetime_now);
static MP_DEFINE_CONST_CLASSMETHOD_OBJ(palmpy_datetime_now_obj,
    MP_ROM_PTR(&palmpy_datetime_now_fun_obj));

static void palmpy_datetime_attr(mp_obj_t self_in, qstr attr, mp_obj_t *dest) {
    palmpy_datetime_t *self = MP_OBJ_TO_PTR(self_in);
    mp_int_t v;
    if (dest[0] != MP_OBJ_NULL) {
        mp_raise_msg(&mp_type_AttributeError, MP_ERROR_TEXT("readonly datetime"));
    }
    if (attr == MP_QSTR_year) v = self->year;
    else if (attr == MP_QSTR_month) v = self->month;
    else if (attr == MP_QSTR_day) v = self->day;
    else if (attr == MP_QSTR_hour) v = self->hour;
    else if (attr == MP_QSTR_minute) v = self->minute;
    else if (attr == MP_QSTR_second) v = self->second;
    else if (attr == MP_QSTR_microsecond) v = self->microsecond;
    else return;
    dest[0] = mp_obj_new_int(v);
}

static void palmpy_datetime_print(const mp_print_t *print, mp_obj_t self_in,
    mp_print_kind_t kind) {
    palmpy_datetime_t *self = MP_OBJ_TO_PTR(self_in);
    (void)kind;
    mp_printf(print, "datetime.datetime(%ld, %ld, %ld, %ld, %ld, %ld, %ld)",
        (long)self->year, (long)self->month, (long)self->day,
        (long)self->hour, (long)self->minute, (long)self->second,
        (long)self->microsecond);
}

static const mp_rom_map_elem_t palmpy_datetime_locals_table[] = {
    { MP_ROM_QSTR(MP_QSTR_now), MP_ROM_PTR(&palmpy_datetime_now_obj) },
    { MP_ROM_QSTR(MP_QSTR_today), MP_ROM_PTR(&palmpy_datetime_now_obj) },
};
static MP_DEFINE_CONST_DICT(palmpy_datetime_locals, palmpy_datetime_locals_table);

static MP_DEFINE_CONST_OBJ_TYPE(
    palmpy_datetime_type,
    MP_QSTR_datetime,
    MP_TYPE_FLAG_NONE,
    make_new, palmpy_datetime_make_new,
    print, palmpy_datetime_print,
    attr, palmpy_datetime_attr,
    locals_dict, &palmpy_datetime_locals
    );

static const mp_rom_map_elem_t palmpy_datetime_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_datetime) },
    { MP_ROM_QSTR(MP_QSTR_datetime), MP_ROM_PTR(&palmpy_datetime_type) },
};
static MP_DEFINE_CONST_DICT(palmpy_datetime_globals, palmpy_datetime_globals_table);

const mp_obj_module_t palmpy_datetime_module = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&palmpy_datetime_globals,
};
MP_REGISTER_MODULE(MP_QSTR_datetime, palmpy_datetime_module);

/* CPython-shaped current-local-time tuple. Explicit epoch conversion and
 * fractional sleep are deferred until large integers / floats are supported. */
static mp_obj_t palmpy_localtime(void) {
    uint32_t values[7];
    if (palmpy_host_service(PALMPY_HOST_LOCALTIME, values)) {
        mp_raise_OSError(MP_EIO);
    }
    mp_obj_t items[9];
    for (size_t i = 0; i < 7; ++i) items[i] = mp_obj_new_int(values[i]);
    int yday = values[2];
    for (int month = 1; month < (int)values[1]; ++month)
        yday += palmpy_month_days(values[0], month);
    items[7] = mp_obj_new_int(yday);
    items[8] = MP_OBJ_NEW_SMALL_INT(-1);
    return mp_obj_new_tuple(9, items);
}
static MP_DEFINE_CONST_FUN_OBJ_0(palmpy_localtime_obj, palmpy_localtime);

static mp_obj_t palmpy_sleep(mp_obj_t duration) {
    mp_int_t seconds = mp_obj_get_int(duration);
    if (seconds < 0) mp_raise_ValueError(MP_ERROR_TEXT("sleep length must be non-negative"));
    uint32_t value = seconds;
    uint32_t status = palmpy_host_service(PALMPY_HOST_SLEEP, &value);
    if (status == PALMPY_HOST_SLEEP_INTERRUPTED) {
        mp_sched_keyboard_interrupt();
        mp_handle_pending(MP_HANDLE_PENDING_CALLBACKS_AND_EXCEPTIONS);
    }
    if (status) mp_raise_OSError(MP_EIO);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_1(palmpy_sleep_obj, palmpy_sleep);

static const mp_rom_map_elem_t palmpy_time_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_time) },
    { MP_ROM_QSTR(MP_QSTR_localtime), MP_ROM_PTR(&palmpy_localtime_obj) },
    { MP_ROM_QSTR(MP_QSTR_sleep), MP_ROM_PTR(&palmpy_sleep_obj) },
};
static MP_DEFINE_CONST_DICT(palmpy_time_globals, palmpy_time_globals_table);
const mp_obj_module_t palmpy_time_module = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&palmpy_time_globals,
};
MP_REGISTER_MODULE(MP_QSTR_time, palmpy_time_module);
