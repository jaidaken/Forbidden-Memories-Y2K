/* Containers, state machines and small algorithms, a piece a line (as daily.c). */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *hh;
/* 0 a vector that grows */
typedef struct { int *at; int n, room; } Vec;
static int add(Vec *v, int x) { if (v->n == v->room) { int more = v->room ? v->room * 2 : 2; int *now = malloc(more * sizeof(int)); if (!now) return 0; if (v->at) memcpy(now, v->at, v->n * sizeof(int)); free(v->at); v->at = now; v->room = more; } v->at[v->n++] = x; return 1; }
static s32 q0(s32 a, s32 b) { Vec v = {0}; s32 sum = 0; for (int i = 0; i < (a & 15); i++) if (!add(&v, b >> i)) break; while (v.n--) sum = sum * 3 + v.at[v.n]; free(v.at); return sum + v.room; }
/* 1 a bit reader over bytes */
typedef struct { const u8 *from; int bit; } Bits;
static u32 take(Bits *b, int n) { u32 v = 0; while (n--) { v = v << 1 | (b->from[b->bit >> 3] >> (7 - (b->bit & 7)) & 1); b->bit++; } return v; }
static s32 q1(s32 a, s32 b) { u8 data[8]; Bits r = {data}; for (int i = 0; i < 8; i++) data[i] = (u8)((i < 4 ? a : b) >> i % 4 * 8); s32 out = 0; for (int i = 1; i < 9; i++) out = out * 5 + take(&r, i); return out + (int)(&r.from[r.bit / 8] - data); }
/* 2 a state machine that changes its own function */
typedef struct Actor { void (*step)(struct Actor *self); int x, wait; } Actor;
static void walking(Actor *self); static void resting(Actor *self) { if (--self->wait <= 0) self->step = walking; }
static void walking(Actor *self) { self->x += 3; if (self->x % 5 == 0) { self->wait = 2; self->step = resting; } }
static s32 q2(s32 a, s32 b) { Actor who = {.step = walking, .x = a % 100}; for (int i = 0; i < (b & 31); i++) who.step(&who); return who.x * 10 + who.wait + (who.step == resting); }
/* 3 run lengths decoded into a caller's buffer */
static int unpack(const char *from, char *to, int room) { char *start = to; while (*from && to - start < room - 1) { int n = 0; while (*from >= '0' && *from <= '9') n = n * 10 + *from++ - '0'; if (!n) n = 1; char c = *from++; while (n-- && to - start < room - 1) *to++ = c; } *to = 0; return (int)(to - start); }
static s32 q3(s32 a, s32 b) { char out[20], code[16]; snprintf(code, sizeof code, "%da%db3cd", a & 7, b & 15); int n = unpack(code, out, (a & 1) ? sizeof out : 9); hh->log(hh, "[%s] %d", out, n); return n; }
/* 4 a heap */
static int heap[16], heaped;
static void sift(int i) { for (;;) { int l = 2 * i + 1, r = l + 1, m = i; if (l < heaped && heap[l] < heap[m]) m = l; if (r < heaped && heap[r] < heap[m]) m = r; if (m == i) return; int t = heap[i]; heap[i] = heap[m], heap[m] = t; i = m; } }
static s32 q4(s32 a, s32 b) { heaped = 0; for (int i = 0; i < 10; i++) { int k = heaped++; heap[k] = (a * (i + 3) ^ b >> i) & 1023; while (k && heap[(k - 1) / 2] > heap[k]) { int t = heap[k]; heap[k] = heap[(k - 1) / 2]; heap[(k - 1) / 2] = t; k = (k - 1) / 2; } } s32 out = 0; while (heaped) { out = out * 7 + heap[0]; heap[0] = heap[--heaped]; sift(0); } return out; }
/* 5 names hashed, a table probed */
static u32 hash(const char *s) { u32 h = 2166136261u; for (; *s; s++) h = (h ^ (u8)*s) * 16777619u; return h; }
static s32 q5(s32 a, s32 b) { static const char *const names[] = {"slime", "dragon", "imp", "golem", NULL}; u32 h = 0; for (const char *const *n = names; *n; n++) h ^= hash(*n) >> (a & 7); return (s32)h + (s32)hash(names[b & 3]) % 1000; }
/* 6 a ring of structures with pointers that wrap */
typedef struct { u8 kind; s16 value; } Msg;
static Msg ring[4], *head = ring, *tail = ring;
static int send(u8 kind, s16 value) { Msg *next = head + 1 == ring + 4 ? ring : head + 1; if (next == tail) return 0; *head = (Msg){kind, value}; head = next; return 1; }
static int receive(Msg *out) { if (tail == head) return 0; *out = *tail++; if (tail == &ring[4]) tail = ring; return 1; }
static s32 q6(s32 a, s32 b) { Msg m = {0}; int n = 0; for (int i = 0; i < (a & 7); i++) n += send((u8)i, (s16)(b + i)); while ((b & 1 || n > 2) && receive(&m)) n = n * 3 + m.value + m.kind; return n; }
/* 7 out parameters, some NULL */
static int parse(const char *s, int *major, int *minor) { char *end; long v = strtol(s, &end, 10); if (end == s) return 0; if (major) *major = (int)v; if (*end != '.') return 1; v = strtol(end + 1, &end, 10); if (minor) *minor = (int)v; return 2 + (*end == 0); }
static s32 q7(s32 a, s32 b) { char s[24]; int x = -1, y = -1; snprintf(s, sizeof s, a & 1 ? "%d.%d" : "%d-%d", a & 255, b & 255); return parse(s, &x, b & 1 ? &y : NULL) * 100000 + x * 300 + y + parse("none", &x, &y); }
/* 8 nested structures, arrays of them by pointer to a member */
typedef struct { struct { s16 x, y; } pos; struct { u8 kind; s8 count[3]; } items[2]; const char *name; } Unit;
static void hurt(s16 *x, s8 *count, int by) { *x -= by; count[by % 3] += by; }
static s32 q8(s32 a, s32 b) { Unit u[2] = {{{1, 2}, {{3, {4, 5, 6}}}, "ork"}, {.name = "elf", .items[1].count[2] = 9}}, *w = &u[a & 1]; hurt(&w->pos.x, w->items[b & 1].count, b & 15); u[0] = *w; w->pos.y = 50; return u[0].pos.x * 1000 + u[0].items[b & 1].count[(b & 15) % 3] + u[0].pos.y + w->items[1].count[2] + w->name[0]; }
/* 9 cleaning up by goto */
static int opened;
static int *open_(int ok) { if (!ok) return NULL; opened++; return calloc(4, sizeof(int)); }
static s32 q9(s32 a, s32 b) { int result = -1, *x = NULL, *y = NULL; opened = 0; x = open_(a & 1); if (!x) goto out; x[1] = b; y = open_(b & 2); if (!y) goto out; y[3] = x[1] / 2; result = y[3] + y[0]; out: free(y); free(x); return result + opened * 7; }
/* 10 text wrapped into lines */
static s32 q10(s32 a, s32 b) { const char *text = "Draw two cards, then put one card from your hand on top"; int wide = 8 + (a & 15), lines = 0; char line[32]; while (*text) { int n = (int)strlen(text), cut; if (n > wide) { for (cut = wide; cut > 0 && text[cut] != ' '; cut--) ; if (!cut) cut = wide; n = cut; } snprintf(line, sizeof line, "%.*s", n > 31 ? 31 : n, text) ; text += n; while (*text == ' ') text++; lines++; } return lines + b % 2; }
/* 11 an array of function results, sizeof of members, offsets by hand */
static s32 q11(s32 a, s32 b) { Unit u = {0}; u8 raw[4] = {1, 2, 3, 4}; s32 n = sizeof u.items / sizeof u.items[0] + sizeof(((Unit *)0)->pos); raw[a & 3] <<= 2; raw[b & 3] = ~raw[b & 3]; return n + raw[0] + raw[1] * 2 + raw[2] * 3 + (raw[3] >> 1) + u.items[0].kind; }
/* 12 string compares, case folding, prefix */
static int same(const char *a, const char *b) { while (*a && *b) { char x = *a++, y = *b++; if (x >= 'A' && x <= 'Z') x += 'a' - 'A'; if (y >= 'A' && y <= 'Z') y |= 32; if (x != y) return 0; } return *a == *b; }
static s32 q12(s32 a, s32 b) { static const char *const w[] = {"Attack", "ATTACK", "attack!", "Defend"}; return same(w[a & 3], w[b & 3]) * 8 + (strncmp(w[a & 3], "Att", 3) == 0) * 4 + (strcmp(w[a & 3], w[b & 3]) < 0) * 2 + !strcmp(w[b & 3], "Defend"); }
/* 13 a tick with accumulated remainder, saturating */
static s32 q13(s32 a, s32 b) { static int rest; rest += a & 0xFF; int steps = rest / 60; rest %= 60; u8 v = 200; v = v + steps * 40 > 255 ? 255 : v + steps * 40; s8 c = (s8)(b & 0x7F); c = c * 2 > 127 ? 127 : c * 2; return v * 1000 + c + rest; }
/* 14 choose by weights */
static s32 q14(s32 a, s32 b) { static const struct { u16 weight; s16 card; } pool[] = {{40, 1}, {0, 2}, {200, 3}, {16, 4}, {0}}; int total = 0, i, at; for (i = 0; pool[i].card; i++) total += pool[i].weight; at = (int)((u32)a % total); for (i = 0; at >= pool[i].weight; i++) at -= pool[i].weight; return pool[i].card * 1000 + at + b % 5; }
/* 15 flags with names joined */
static s32 q15(s32 a, s32 b) { static const char *const names[] = {"fire", "ice", "wind"}; char out[32] = ""; for (int i = 0; i < 3; i++) if (a >> i & 1) { if (*out) strcat(out, "|"); strcat(out, names[i]); } if (!out[0]) strcpy(out, "none"); hh->log(hh, "%s", out); return (s32)strlen(out) + (b & 1); }
/* 16 linked list turned round, removed from while walking */
typedef struct L { int v; struct L *next; } L;
static s32 q16(s32 a, s32 b) { L cells[6], *list = NULL, *back = NULL, **p; for (int i = 0; i < 6; i++) cells[i].v = a >> i * 2 & 15, cells[i].next = list, list = &cells[i]; for (p = &list; *p;) if (((*p)->v & 3) == (b & 3)) *p = (*p)->next; else p = &(*p)->next; while (list) { L *n = list->next; list->next = back; back = list; list = n; } s32 r = 0; for (; back; back = back->next) r = r * 17 + back->v; return r; }
/* 17 sound samples made with a phase in 16.16 */
static s32 q17(s32 a, s32 b) { s16 wave[16]; u32 phase = 0, step = (u32)(a & 0xFFFF) << 4; s32 sum = 0; for (int i = 0; i < 16; i++, phase += step) wave[i] = (s16)((phase >> 16 & 1 ? 1 : -1) * (12000 - i * 500)); for (int i = 0; i < 16; i++) sum += wave[i] * (i ^ (b & 7)); return sum; }
/* 18 a menu with wrap and held repeat */
static s32 q18(s32 a, s32 b) { static struct { int row, held; u16 last; } m; u16 pad = (u16)(a & 0x50); int fired = 0; if (pad == m.last && pad) { if (++m.held > 2 && m.held % 2) fired = 1; } else m.held = 0, fired = pad != 0; m.last = pad; if (fired) m.row = (m.row + (pad & 0x10 ? 4 : 1)) % 5; return m.row * 10 + m.held % 7 + b % 2; }
/* 19 recursion through a table, mutual */
static int even(int n); static int odd(int n) { return n == 0 ? 0 : even(n - 1); } static int even(int n) { return n == 0 ? 1 : odd(n - 1); }
static int (*const parity[])(int) = {even, odd};
static s32 q19(s32 a, s32 b) { return parity[a & 1](b & 63) * 2 + (*parity[b & 1])(a & 63) + (**parity)(3); }
/* 20 int to hex by table, char arithmetic, tolower by hand */
static s32 q20(s32 a, s32 b) { char s[9]; for (int i = 7; i >= 0; i--, a = (s32)((u32)a >> 4)) s[i] = "0123456789ABCDEF"[a & 15]; s[8] = '\0'; for (char *p = s; *p; ++p) if (*p > '9' && b & 1) *p += 32; hh->log(hh, "0x%s|%*d|%-*d|%.*f", s, a & 7, 12, b & 7, 5, b & 3, 1.5); return s[0] * 256 + s[7]; }
/* 21 a struct returned and used at once, compared field by field */
typedef struct { int x, y; } P; static P at(int x, int y) { return (P){x, y}; } static P plus(P a, P b) { a.x += b.x; a.y += b.y; return a; }
static int eq(P a, P b) { return a.x == b.x && a.y == b.y; }
static s32 q21(s32 a, s32 b) { P o = at(a & 15, b & 15), q = plus(o, at(1, -1)); q = plus(q, q); return plus(o, q).y * 100 + eq(q, plus(q, at(0, 0))) + o.x + at(b & 3, 2).x; }
/* 22 arrays by reference that a function fills, two dimensional */
static void fill_(s16 grid[3][4], int v) { for (int y = 0; y < 3; y++) for (int x = 0; x < 4; x++) grid[y][x] = (s16)(v * y - x); }
static int column(const s16 (*grid)[4], int x) { return grid[0][x] + grid[1][x] + (*(grid + 2))[x]; }
static s32 q22(s32 a, s32 b) { s16 g[3][4]; fill_(g, a % 100); g[b & 1][2] ^= 5; return column((const s16 (*)[4])g, b & 3) * 10 + g[2][a & 3]; }
/* 23 a queue of closures */
static struct { void (*fn)(int *, int); int arg; } jobs[4]; static int queued;
static void more(int *t, int n) { *t += n; } static void less(int *t, int n) { *t -= n * 2; }
static void later(void (*fn)(int *, int), int arg) { if (queued < 4) { jobs[queued].fn = fn; jobs[queued++].arg = arg; } }
static s32 q23(s32 a, s32 b) { int total = 0; queued = 0; later(more, a & 63); later(b & 1 ? less : more, b & 63); if (a & 2) later(&less, 5); for (int i = 0; i < queued; i++) jobs[i].fn(&total, jobs[i].arg); return total; }
static s32 (*const all[])(s32, s32) = {q0, q1, q2, q3, q4, q5, q6, q7, q8, q9, q10, q11, q12, q13, q14, q15, q16, q17, q18, q19, q20, q21, q22, q23};
static s32 every(s32 w, s32 a, s32 b) { return all[w](a, b); }
const int piece_counts[] = {24, 0, 0, 0, 0};
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod) { hh = from; mod->api = MEMORIES_MOD_API; return hh->hook(hh, (void *)Color_HslToBgr555Pixel, (void *)every, NULL); }
