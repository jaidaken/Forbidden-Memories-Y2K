/* The game's records and numbers through the mod's own functions and structures, a piece a line (as daily.c). */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *hh;
/* 0 one function for numbers of the mod's and of the game's */
static void bump(s32 *n, int by) { *n = *n / 2 + by; }
static s32 y0(s32 a, s32 b) { s32 own = a; bump(&own, 3); bump(&gTest_adwNumbers[b & 7], a & 255); return own + gTest_adwNumbers[b & 7] / 3; }
/* 1 a record copied out, changed, and put back when it is better */
static s32 y1(s32 a, s32 b) { TestRecord r = gTest_aRecords[a & 3]; r.a += (s16)b; r.list[2] = (u16)a; r.middle = 77; if (r.a > gTest_aRecords[b & 3].a) r.next = gTest_aRecords[b & 3].next, gTest_aRecords[b & 3] = r; return r.a + gTest_aRecords[b & 3].list[2] + r.at[1].y; }
/* 2 own structures that point to the game's */
typedef struct { TestRecord *record; int score; } Pick; static Pick picks[3];
static int score_of(const TestRecord *r) { return r->a / 16 + r->b * 2 - r->c; }
static s32 y2(s32 a, s32 b) { int n = 0; for (int i = 0; i < RECORDS && n < 3; i++) { TestRecord *r = &gTest_aRecords[i]; if ((r->b ^ a) & 1) continue; picks[n].record = r; picks[n++].score = score_of(r); } Pick *best = NULL; for (Pick *p = picks; p < picks + n; p++) if (!best || p->score > best->score) best = p; if (!best) return -1; best->record->d ^= b; return best->score * 10 + (s32)(best->record - gTest_aRecords); }
/* 3 a table of addresses of the game's */
static s32 *const watched[] = {&gTest_adwNumbers[0], &gTest_adwNumbers[3], &gTest_aRecords[1].d};
static s32 y3(s32 a, s32 b) { static s32 before[3]; int changed = 0; for (int i = 0; i < 3; i++) { if (*watched[i] != before[i]) changed |= 1 << i; before[i] = *watched[i]; } *watched[(u32)a % 3] += b & 3; return changed; }
/* 4 a text of the game's read, compared, written with care */
static int read_text(char *out, int room) { int n = 0; while (n < room - 1 && gTest_abText[n]) out[n] = gTest_abText[n], n++; out[n] = 0; return n; }
static s32 y4(s32 a, s32 b) { char s[12]; int n = read_text(s, (a & 7) + 2); if (strncmp(s, "A text", 6) == 0 && b & 1) memcpy(gTest_abText, "B", 1); else gTest_abText[0] = 'A'; hh->log(hh, "%s %.4s", s, (const char *)gTest_abText); return n; }
/* 5 a structure of the game's inside, by pointer, with one's own beside it */
typedef struct { s16 x, y; } Pt; static void shift(Pt *p, int dx, int dy) { p->x += dx; p->y -= dy; }
static s32 y5(s32 a, s32 b) { Pt own = {1, 2}; Pt *g = (Pt *)&gTest_aRecords[a & 3].at[b & 1]; shift(&own, a, 3); shift(g, b, 1); return own.x + g->y * 2 + own.y; }
/* 6 saved and restored around a call */
static s32 y6(s32 a, s32 b) { u16 flags = gTest_wFlags; s32 kept[8]; memcpy(kept, gTest_adwNumbers, sizeof kept); gTest_wFlags = 0xFFFF; memset(gTest_adwNumbers, 0, sizeof gTest_adwNumbers); s32 r = Color_HslToBgr555Pixel == NULL; BuildDeck_AddCard(&gTest_aRecords[a & 3], b & 15); memcpy(gTest_adwNumbers, kept, sizeof kept); gTest_wFlags = flags ^ 1; return r + gTest_aRecords[a & 3].a + kept[b & 7] / 5; }
/* 7 the game's list, cut and joined */
static int length_(const TestRecord *r) { int n = 0; for (; r; r = r->next) n++; return n; }
static s32 y7(s32 a, s32 b) { TestRecord *first = gTest_pFirst; int n = length_(first); if (n > 1 && a & 1) { gTest_pFirst = first->next; TestRecord *last = first->next; while (last->next) last = last->next; last->next = first; first->next = NULL; } return length_(gTest_pFirst) * 10 + (gTest_pFirst == first) + (b & 1); }
/* 8 fields by a loop over their addresses */
static s32 y8(s32 a, s32 b) { TestRecord *r = &gTest_aRecords[(u32)a % RECORDS]; u16 *list = r->list; s32 n = 0; for (int i = 0; i < 4; i++) n = n * 3 + (list[i] >>= i == (b & 3)); s16 *x = &r->at[0].x; x[0]++; return n + *x; }
/* 9 a game function given one's own memory, and what it gives */
static s32 y9(s32 a, s32 b) { TestRect q = {(s16)a, (s16)b, 3, 4}; const TestRecord *effects = NULL; int n = Cards_MonsterEffects(a & 3, &effects); TestRecord *m = ModelEffect_GetCoefficient(b & 3); m->c++; return Ai_FindFavorableFieldTarget(&q) + n * 100 + (effects ? effects->b : -1) + m->c + q.w; }
static s32 (*const all[])(s32, s32) = {y0, y1, y2, y3, y4, y5, y6, y7, y8, y9};
static s32 every(s32 w, s32 a, s32 b) { return all[w](a, b); }
const int piece_counts[] = {10, 0, 0, 0, 0};
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod) { hh = from; mod->api = MEMORIES_MOD_API; return hh->hook(hh, (void *)Color_HslToBgr555Pixel, (void *)every, NULL); }
