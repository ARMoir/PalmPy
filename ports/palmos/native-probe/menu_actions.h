/* Native Palm menu events share the existing control dispatch paths.
 * Menu item IDs = corresponding button IDs + 10000. Keep IDs scoped to
 * the current form; unrelated menu events are left to the system/form.
 */
#ifndef PALMPY_MENU_ACTIONS_H
#define PALMPY_MENU_ACTIONS_H
#include <Menu.h>

static Boolean palmpy_menu_event(EventType *event) {
    UInt16 error = 0;
    return MenuHandleEvent(NULL, event, &error);
}

static UInt16 palmpy_action_id(const EventType *event, UInt16 form_id) {
    if (event->eType == ctlSelectEvent) return event->data.ctlSelect.controlID;
    if (event->eType == menuEvent) {
        UInt16 id = event->data.menu.itemID;
        if (id > form_id + 10000 && id < form_id + 10100) return id - 10000;
    }
    return 0;
}
#endif
