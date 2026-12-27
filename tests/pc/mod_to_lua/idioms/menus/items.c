#include "ui.h"
const char *const kinds[] = {"dragon", "spellcaster", "warrior", NULL};
struct Settings settings = {.volume = 50, .sound = true, .name = "Yugi"};
static void louder(Item *self, Menu *menu) { settings.volume = settings.volume >= 100 ? 0 : settings.volume + 25; snprintf(self->value, sizeof self->value, "%d%%", settings.volume); ui_status("%s of %s", self->label, menu->title); }
static void toggle(Item *self, Menu *menu) { (void)menu; settings.sound = !settings.sound; strcpy(self->value, settings.sound ? "on" : "off"); }
static void kind(Item *self, Menu *menu) { const char *const *k = &kinds[++self->number]; if (!*k) self->number = 0, k = kinds; strncpy(self->value, *k, sizeof self->value - 1); if (self != menu->items) ui_status("%s", *k); }
static const char *hint(int cursor) { return cursor ? "press X" : settings.sound ? "loud" : "quiet"; }
static Item sub_items[] = {{"Volume", "50%", 0, louder}, {.label = "Sound", .value = "on", .pick = toggle}, {"Back"}};
static Item items[] = {{"Options", .sub = &sub_menu}, {"Kind", "", -1, kind}, {"Nothing"}};
Menu sub_menu = {"Options", sub_items, 3, 0, hint}, main_menu = {.title = "Main", .items = items, .count = sizeof items / sizeof *items};
