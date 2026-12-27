#ifndef UI_H
#define UI_H
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_ITEMS 6
typedef struct Item Item;
typedef struct { const char *title; Item *items; int count, cursor; const char *(*footer)(int cursor); } Menu;
struct Item { const char *label; char value[12]; int number; void (*pick)(Item *self, Menu *menu); Menu *sub; };
extern const MemoriesModHost *host;
extern Menu main_menu, sub_menu;
extern char status[32];
extern const char *const kinds[];
extern struct Settings { int volume; bool sound; char name[10]; } settings;
void ui_status(const char *format, ...);
bool ui_move(Menu *menu, int by);
Menu *ui_press(void);
const char *ui_describe(const Item *item);
extern Menu *current;
#endif
