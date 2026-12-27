/* A mod of three files whose tables point to one another, and are pointed to before they are filled. */
#include "ui.h"
const MemoriesModHost *host;
static s32 w0(s32 a, s32 b) { int moved = ui_move(current, a & 1 ? 1 : -1); if (b & 1) ui_press(); const Item *i = &current->items[current->cursor]; host->log(host, "%s > %s | %s | %s", current->title, ui_describe(i), status, current->footer ? current->footer(current->cursor) : "-"); return moved * 1000 + settings.volume + current->count; }
static s32 w1(s32 a, s32 b) { char *n = settings.name; size_t at = strlen(n); if (at + 1 < sizeof settings.name && a & 1) n[at] = (char)('a' + (b & 15)), n[at + 1] = 0; else if (at) n[at - 1] = 0; host->log(host, "%s", settings.name); struct Settings copy = settings; copy.name[0] = '#'; return (s32)strlen(copy.name) * 10 + (settings.name[0] == '#'); }
static s32 w2(s32 a, s32 b) { int n = 0; for (const char *const *k = kinds; *k; k++) n += (*k)[(u32)a % 6]; Item one = main_menu.items[1]; one.number += 5; snprintf(one.value, sizeof one.value, "%d", b & 511); host->log(host, "%s %s", ui_describe(&one), main_menu.items[1].value); return n + one.number - main_menu.items[1].number; }
typedef struct Link { struct Link *next; int v; } Link;
static s32 w3(s32 a, s32 b) { static Link two[2] = {{&two[1], 3}, {two, 4}}, one = {&one, 5}, *at = &two[0]; at = a & 1 ? at->next : &one; at->v += b & 3; if (a & 2) at = two; return at->v * 100 + at->next->v + one.next->v; }
static int numbers[4]; static int *cursor = &numbers[2], **to_cursor = &cursor; static int numbers[4] = {1, 2, 3, 4};
static Link tail, head = {&tail, 1}; static Link *ends[] = {&head, &tail}; static Link tail = {&head, 2};
static s32 w4(s32 a, s32 b) { **to_cursor += a & 7; if (b & 1) *to_cursor = numbers + (a & 3); ends[b & 1]->v++; return numbers[2] * 100 + *cursor + head.next->v * 3 + ends[1]->next->v + tail.next->next->v; }
static s32 (*const all[])(s32, s32) = {w0, w1, w2, w3, w4};
static s32 every(s32 w, s32 a, s32 b) { return all[w](a, b); }
const int piece_counts[] = {5, 0, 0, 0, 0};
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod) { host = from; mod->api = MEMORIES_MOD_API; return host->hook(host, (void *)Color_HslToBgr555Pixel, (void *)every, NULL); }
