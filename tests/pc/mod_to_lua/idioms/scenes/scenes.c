/* Tables of tables, rings, slots, scenes and structures with texts in them, a piece a line (as daily.c). */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *hh;
/* 0 a table of tables with counts, walked by name */
typedef struct { const char *key; const char *const *words; int count; } Set;
static const char *const reds[] = {"fire", "blood"}; static const char *const blues[] = {"sea", "sky", "ice"};
static const Set sets[] = {{"red", reds, 2}, {"blue", blues, 3}, {NULL, NULL, 0}};
static const char *word_at(const char *key, int n) { for (const Set *s = sets; s->key; s++) if (!strcmp(s->key, key)) return n < s->count ? s->words[n] : ""; return NULL; }
static s32 x0(s32 a, s32 b) { const char *w = word_at(a & 1 ? "blue" : a & 2 ? "red" : "green", b & 3); hh->log(hh, "%s", w ? w : "?"); return w ? w[0] : -1; }
/* 1 a history ring of texts, newest first */
static char history[4][12]; static unsigned written;
static void push_(const char *t) { strncpy(history[written % 4], t, sizeof history[0] - 1); history[written % 4][11] = '\0'; written++; }
static const char *back(unsigned n) { return n < written && n < 4 ? history[(written - 1 - n) % 4] : ""; }
static s32 x1(s32 a, s32 b) { char t[20]; snprintf(t, sizeof t, "cmd %d", a); push_(t); for (unsigned i = 0; i < 4; i++) hh->log(hh, "%u %s", i, back(i)); return back(b & 7)[0] + (s32)(written > 3); }
/* 2 a sub-array given back, and changed through it */
static s16 rows_[3][4]; static s16 *row_of(int y) { return rows_[(u32)y % 3]; }
static s32 x2(s32 a, s32 b) { s16 *r = row_of(a); r[b & 3] += 7; row_of(b)[1]--; memcpy(row_of(a + 1), row_of(b), sizeof rows_[0]); s32 n = 0; for (int y = 0; y < 3; y++) for (int x = 0; x < 4; x++) n = n * 3 + row_of(y)[x]; return n; }
/* 3 a structure with fixed texts in an array, found and removed */
typedef struct { char id[8]; int uses; } Slot; static Slot slots_[4]; static int used_;
static Slot *find_(const char *id) { for (int i = 0; i < used_; i++) if (strcmp(slots_[i].id, id) == 0) return &slots_[i]; return NULL; }
static s32 x3(s32 a, s32 b) { char id[8]; snprintf(id, sizeof id, "s%d", a & 7); Slot *s = find_(id); if (s) { if (++s->uses > 2) { *s = slots_[--used_]; memset(&slots_[used_], 0, sizeof(Slot)); } } else if (used_ < 4) { s = &slots_[used_++]; strcpy(s->id, id); s->uses = b & 1; } s32 n = used_; for (int i = 0; i < used_; i++) n = n * 5 + slots_[i].id[1] + slots_[i].uses; return n; }
/* 4 a function that takes and returns structures with texts */
typedef struct { char text[16]; int len; } Str; static Str str_(const char *t) { Str s = {.len = (int)strlen(t)}; snprintf(s.text, sizeof s.text, "%s", t); return s; }
static Str join_(Str a, Str b) { if (a.len + b.len < 16) { memcpy(a.text + a.len, b.text, b.len + 1); a.len += b.len; } return a; }
static s32 x4(s32 a, s32 b) { Str s = join_(str_(a & 1 ? "blue" : "red"), str_("-eyes")); Str t = s; t.text[0] = 'X'; if (b & 1) s = join_(s, str_("abcdefgh")); hh->log(hh, "%s %s %d", s.text, t.text, s.len); return s.len * 100 + t.len; }
/* 5 a cutscene: steps with a tagged argument */
typedef enum { SAY, WAIT, GOTO, CALL, STOP } Op_; typedef struct { Op_ op; int n; const char *text; int (*fn)(int); } Step;
static int twice(int n) { return n * 2; }
static const Step scene[] = {{SAY, 0, "hi"}, {WAIT, 2}, {CALL, 5, NULL, twice}, {GOTO, 5}, {SAY, 0, "never"}, {SAY, 1, "bye"}, {STOP}};
static s32 x5(s32 a, s32 b) { static int at, wait; int r = 0; for (int turn = 0; turn < 3; turn++) { const Step *s = scene + at; if (wait) { wait--; continue; } at++; switch (s->op) { case SAY: hh->log(hh, "%s%d", s->text, s->n + (a & 1)); break; case WAIT: wait = s->n; break; case GOTO: at = s->n; break; case CALL: r += s->fn(s->n + (b & 3)); break; case STOP: at = 0; return r; } } return r * 100 + at * 10 + wait; }
/* 6 numbers written into a fixed field, right to left, by pointer */
static void digits(char *end, int width, unsigned v) { while (width-- > 0) { *--end = v || !width ? '0' + v % 10 : ' '; v /= 10; } }
static s32 x6(s32 a, s32 b) { char s[13] = "LP:     /   "; digits(s + 8, 5, (u32)a % 100000); digits(&s[12], 3, b & 511); hh->log(hh, "[%s]", s); return s[7] * 100 + s[11]; }
/* 7 a lazily filled cache with a sentinel, by reference */
static int cache[16]; static bool filled; static int slow_(int n) { return n < 2 ? n : slow_(n - 1) + slow_(n - 2); }
static int *cached(int n) { if (!filled) { for (size_t i = 0; i < sizeof cache / sizeof *cache; i++) cache[i] = -1; filled = true; } int *c = &cache[n & 15]; if (*c < 0) *c = slow_(n & 15); return c; }
static s32 x7(s32 a, s32 b) { int *p = cached(a); if (b & 1) cached(b)[0] ^= 1; return *p + *cached(a + b) * 1000; }
/* 8 timers that count in different units, struct array sorted by next */
typedef struct { int at, every; char mark; } T_; static s32 x8(s32 a, s32 b) { T_ t[3] = {{a & 7, 5, 'a'}, {b & 7, 3, 'b'}, {4, 4, 'c'}}; char out[24]; int n = 0; for (int now = 0; now < 12; now++) for (T_ *p = t; p < &t[3]; ++p) if (now >= p->at && n < 23) out[n++] = p->mark, p->at = now + p->every; out[n] = '\0'; hh->log(hh, "%s", out); return n; }
/* 9 bits packed and unpacked by a table of widths */
static const u8 widths[] = {3, 5, 1, 7}; static s32 x9(s32 a, s32 b) { u32 packed = 0; int f[4] = {a, b, a >> 5, b >> 9}, at = 0; for (int i = 0; i < 4; at += widths[i++]) packed |= ((u32)f[i] & ((1u << widths[i]) - 1)) << at; s32 r = 0; for (int i = 3; i >= 0; i--) { at -= widths[i]; r = r * 131 + (s32)(packed >> at & ((1 << widths[i]) - 1)); } return r + (s32)packed; }
/* 10 a text compared while it is typed: prefix, completion */
static s32 x10(s32 a, s32 b) { static const char *const all_[] = {"attack", "activate", "end turn", "defend"}; char typed[8]; int n = (a & 3) + 1; memcpy(typed, all_[b & 3], n); typed[n] = 0; int hits = 0; const char *first = NULL; for (int i = 0; i < 4; i++) if (!strncmp(all_[i], typed, strlen(typed))) { hits++; if (!first) first = all_[i]; } hh->log(hh, "%s -> %s%s", typed, first, first + n); return hits; }
/* 11 max by a key function, structures by pointer */
static int key_len(const Slot *s) { return (int)strlen(s->id); } static int key_uses(const Slot *s) { return -s->uses; }
static const Slot *best_(const Slot *v, int n, int (*key)(const Slot *)) { const Slot *top_ = v; while (--n > 0) if (key(++v) > key(top_)) top_ = v; return top_; }
static s32 x11(s32 a, s32 b) { Slot v[3] = {{"ab", a & 15}, {"abcd", b & 15}, {"abc", 7}}; const Slot *k = best_(v, 3, a & 1 ? key_len : key_uses); return (s32)(k - v) * 100 + k->uses; }
static s32 (*const all[])(s32, s32) = {x0, x1, x2, x3, x4, x5, x6, x7, x8, x9, x10, x11};
static s32 every(s32 w, s32 a, s32 b) { return all[w](a, b); }
const int piece_counts[] = {12, 0, 0, 0, 0};
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod) { hh = from; mod->api = MEMORIES_MOD_API; return hh->hook(hh, (void *)Color_HslToBgr555Pixel, (void *)every, NULL); }
