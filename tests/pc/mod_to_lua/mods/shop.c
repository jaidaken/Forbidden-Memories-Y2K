/* A shop: items and a purse reached through getters, a basket, receipts. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>
typedef struct { const char *name; s16 price; u8 stock; } Item;
typedef struct { int gold, spent; struct { u8 item, count; } basket[4]; } Customer;
static const MemoriesModHost *host;
static Item items[] = {{"Sword", 120, 3}, {"Shield", 90, 5}, {"Potion", 15, 40}, {"Crown", 999, 1}, {"Map", 45, 7}};
static Customer customers[2] = {{.gold = 3000}, {.gold = 700, .basket = {{2, 1}}}};
static int turn, chosen, visits;
static u16 before;
static char receipt[3][40];

static Customer *current(void) { visits++; return &customers[turn & 1]; }
static Item *item_at(int index) { return &items[index % 5]; }
static u8 *slot_of(Customer *who, int item)
{
    int i;
    for (i = 0; i < 4; i++) if (who->basket[i].count && who->basket[i].item == item) return &who->basket[i].count;
    for (i = 0; i < 4; i++) if (!who->basket[i].count) { who->basket[i].item = item; return &who->basket[i].count; }
    return NULL;
}
static void note(const char *what, const Item *item, int price)
{
    memmove(receipt[1], receipt[0], sizeof receipt - sizeof receipt[0]);
    snprintf(receipt[0], sizeof receipt[0], price < 0 ? "%s %s: +%d" : "%s %s: %d", what, item->name, price < 0 ? -price : price);
}
static int buy(int index)
{
    Item *item = item_at(index);
    u8 *slot;
    if (!item->stock || current()->gold < item->price) return 0;
    if ((slot = slot_of(current(), index)) == NULL) return -1;
    (*slot)++;
    item->stock--;
    current()->gold -= item->price;
    current()->spent += item->price;
    note("bought", item, item->price);
    return *slot;
}
static int sell(int index)
{
    u8 *slot = slot_of(current(), index);
    if (!slot || !*slot) return 0;
    --*slot;
    item_at(index)->stock++;
    current()->gold += item_at(index)->price / 2;
    note("sold", item_at(index), -(item_at(index)->price / 2));
    return 1;
}
static int (*const actions[4])(int) = {buy, sell, NULL, buy};
static void frame(void)
{
    u16 held = host->pad(host, 0), pressed = held & ~before;
    int i;
    before = held;
    if (pressed & 0x20) chosen = (chosen + 1) % 5;
    if (pressed & 0x80) chosen = (chosen + 4) % 5;
    if (pressed & 1) turn++;
    for (i = 0; i < 4; i++) if (pressed >> (i + 12) & 1 && actions[i]) actions[i](chosen);
    if (pressed & 0x40) item_at(chosen)->price += customers[turn & 1].gold & 3;
}
static void overlay(void)
{
    const Customer *who = &customers[turn & 1];
    char line[64];
    int i, y = 30;
    snprintf(line, sizeof line, "%s%d gold, %d spent, %d visits", turn & 1 ? "CPU: " : "", who->gold, who->spent, visits);
    host->draw_text(host, 10, 14, line, 0xFFE080, 1);
    for (i = 0; i < 5; i++, y += 12) {
        snprintf(line, sizeof line, "%s%-8s%4d x%u", i == chosen ? "> " : "  ", items[i].name, items[i].price, items[i].stock);
        host->draw_text(host, 10, y, line, items[i].stock ? 0xFFFFFF : 0x808080, 1);
    }
    for (i = 0; i < 3 && receipt[i][0]; i++) host->draw_text(host, 200, 30 + i * 12, receipt[i], 0xA0A0A0, 1);
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->overlay = overlay;
    return 1;
}
