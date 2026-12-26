#include "ui.h"
char status[32] = "ready";
Menu *current = &main_menu;
static Menu *trail[4];
static int depth;
void ui_status(const char *format, ...) { va_list a; va_start(a, format); vsnprintf(status, sizeof status, format, a); va_end(a); }
bool ui_move(Menu *menu, int by) { int old = menu->cursor; menu->cursor = (menu->cursor + by + menu->count) % menu->count; return old != menu->cursor; }
Menu *ui_press(void) {
    Item *item = &current->items[current->cursor];
    if (item->sub) { if (depth < 4) trail[depth++] = current; current = item->sub; return current; }
    if (item->pick) item->pick(item, current);
    else if (depth) current = trail[--depth];
    return current;
}
const char *ui_describe(const Item *item) { static char text[40]; if (!item->value[0]) return item->label; snprintf(text, sizeof text, "%s: %s", item->label, item->value); return text; }
