/* Pointers to pointers, structures through what functions give, places that are assigned over, a piece a line (as daily.c). */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *hh;
typedef struct { int x, y; s16 v[3]; } B;
typedef struct Q { struct Q *next; B b; int id; } Q;
static B bs[4]; static int cur_;
static B *cur(void) { return &bs[cur_++ & 3]; }
/* 0 assignment through what a function gives, both ways */
static s32 t0(s32 a, s32 b) { cur_ = a & 3; *cur() = (B){a, b, {1, 2, 3}}; B k = *cur(); *cur() = *cur(); k.v[b & 1] += 5; return k.x + k.v[0] * 3 + bs[a & 3].v[2] + cur_ + (bs[(a + 2) & 3].x == bs[(a + 3) & 3].x); }
/* 1 a pointer into an array element that is assigned over */
static s32 t1(s32 a, s32 b) { B two[2] = {{1, 2, {3, 4, 5}}, {a, b, {6, 7, 8}}}, *p = &two[0]; s16 *q = &two[0].v[1]; int *x = &two[0].x; two[0] = two[1]; p->y++; *q += 10; *x -= 1; return two[0].x + two[0].y * 2 + two[0].v[1] * 3 + p->v[2] + two[1].v[1]; }
/* 2 swap by pointers: numbers, structures, pointers */
static void swap_int(int *x, int *y) { int t = *x; *x = *y; *y = t; } static void swap_b(B *x, B *y) { B t = *x; *x = *y; *y = t; } static void swap_p(B **x, B **y) { B *t = *x; *x = *y; *y = t; }
static s32 t2(s32 a, s32 b) { B k = {a, b}, l = {b, a, {9}}, *p = &k, *q = &l; swap_int(&k.x, &l.y); swap_b(&k, &l); swap_p(&p, &q); swap_int(&p->x, &q->x); return k.x * 2 + l.x + p->v[0] * 100 + (p == &l) + k.v[0]; }
/* 3 a list through a pointer to pointer, sorted insert, count, free */
static s32 t3(s32 a, s32 b) { Q *list = NULL, **at; int n = 0; for (int i = 0; i < 5; i++) { Q *q = calloc(1, sizeof *q); if (!q) return -1; q->id = (a >> i * 3) & 31; q->b.v[i % 3] = (s16)i; for (at = &list; *at && (*at)->id < q->id; at = &(*at)->next) {} q->next = *at; *at = q; } s32 r = 0; while (list) { Q *q = list; r = r * 11 + q->id + q->b.v[b & 1]; list = q->next; free(q); n++; } return r + n; }
/* 4 arrays of pointers to pointers, a grid of cells found by function */
static Q cells[2][3]; static Q *grid[2][3];
static Q **slot(int y, int x) { return &grid[y & 1][(u32)x % 3]; }
static s32 t4(s32 a, s32 b) { for (int y = 0; y < 2; y++) for (int x = 0; x < 3; x++) cells[y][x].id = y * 3 + x, grid[y][x] = &cells[y][x]; Q *t = *slot(a, b); *slot(a, b) = *slot(b, a); *slot(b, a) = t; (*slot(a, a))->id += 10; s32 r = 0; for (int i = 0; i < 6; i++) r = r * 3 + grid[i / 3][i % 3]->id; return r; }
/* 5 out structures, returned flags */
static bool split_(int v, B *out) { if (v % 3 == 0) return false; out->x = v / 3; out->y = v % 3; memset(out->v, v & 1 ? -1 : 0, sizeof out->v); return true; }
static s32 t5(s32 a, s32 b) { B o = {7, 7, {7, 7, 7}}; int r = split_(a, &o) ? o.x : -1; r += split_(b, &o) * 5; return r + o.y * 100 + o.v[2]; }
/* 6 one array walked by two pointers, a gap closed */
static s32 t6(s32 a, s32 b) { int v[8], *to = v, *from = v, *end = v + 8; for (int i = 0; i < 8; i++) v[i] = (a >> i * 2) & 7; for (; from != end; from++) if (*from != (b & 7)) *to++ = *from; int n = (int)(to - v); while (to < end) *to++ = -1; s32 r = n; for (int i = 0; i < 8; i++) r = r * 5 + v[i]; return r; }
/* 7 structures in structures by value and pointer, parent links */
typedef struct Part { struct Part *parent; struct { int hp, most; } life; struct Part *kids[2]; } Part;
static int damage(Part *p, int n) { if (!p) return 0; int took = n > p->life.hp ? p->life.hp : n; p->life.hp -= took; return took + damage(p->parent, n - took); }
static s32 t7(s32 a, s32 b) { Part body = {.life = {50, 50}}, arm = {&body, {10, 12}}, hand = {.parent = &arm, .life.hp = 3}; body.kids[0] = &arm; arm.kids[a & 1] = &hand; int r = damage(&hand, a & 63); Part *k = body.kids[0]->kids[b & 1]; return r * 10000 + body.life.hp * 100 + arm.life.hp + (k ? k->life.hp : -5); }
/* 8 callbacks that keep a pointer */
static struct { void (*done)(void *who, int n); void *who; } wait_[2]; static int waits;
static void on_done(void *who, int n) { B *k = who; k->x += n; k->v[n & 1]++; } static void on_int(void *who, int n) { *(int *)who = n; }
static s32 t8(s32 a, s32 b) { B k = {a & 63}; int n = 0; waits = 0; wait_[waits].done = on_done; wait_[waits++].who = &k; wait_[waits].done = on_done, wait_[waits++].who = &bs[1]; bs[1].x = 5; for (int i = 0; i < waits; i++) wait_[i].done(wait_[i].who, b & 15); return k.x * 100 + bs[1].x + k.v[b & 1] + n; }
/* 9 a pool with a free list by index */
static struct { s8 next; u8 used; int v; } pool[4]; static s8 free_ = -2;
static int get_(void) { if (free_ == -2) { for (int i = 0; i < 4; i++) pool[i].next = i < 3 ? i + 1 : -1; free_ = 0; } int at = free_; if (at < 0) return -1; free_ = pool[at].next; pool[at].used = 1; return at; }
static void drop_(int at) { if (at < 0 || !pool[at].used) return; pool[at].used = 0; pool[at].next = free_; free_ = (s8)at; }
static s32 t9(s32 a, s32 b) { int x = get_(), y; if (x >= 0) pool[x].v = a; drop_(b & 3); y = get_(); if (a & 1) drop_(y); return x * 100 + y * 10 + free_; }
/* 10 const structures given by value to functions that change them, chained */
static B moved(B k, int dx) { k.x += dx; k.v[2] = (s16)k.x; return k; }
static s32 t10(s32 a, s32 b) { const B k = {a & 1023, b & 1023, {1}}; B r = moved(moved(k, 3), -(b & 7)); return k.x + r.x * 3 + r.v[2] + moved(r, 1).v[2] + r.v[0]; }
/* 11 a pointer to the last element, going down */
static s32 t11(s32 a, s32 b) { u16 v[5] = {1, 2, 3, 4, 5}; s32 r = 0; for (u16 *p = v + 4; p >= v; p--) { *p = (u16)(*p * a); r = r * 7 + *p; } u16 *m = &v[(u32)b % 5]; return r + m[0] + (s32)(m - v) + (m > v) * 9; }
/* 12 a volatile counter, a register variable, const pointers */
static volatile int ticks;
static s32 t12(s32 a, s32 b) { register int i; int *const p = (int *)&ticks; for (i = 0; i < (a & 7); i++) ticks++; *p += b & 3; return ticks & 0xFFFF; }
/* 13 an int's bytes, halves by casts */
static s32 t13(s32 a, s32 b) { u32 v = (u32)a; u8 *p = (u8 *)&v; u16 hi = *((u16 *)&v + 1); p[1] ^= (u8)b; return (s32)(v ^ hi) + p[3]; }
/* 14 static structure through several functions, an early copy */
static struct { int mode; B b; } game; static void enter(int m) { game.mode = m; if (m == 2) memset(&game.b, 0, sizeof game.b); else game.b.x += m; }
static s32 t14(s32 a, s32 b) { B old = game.b; enter(a & 3); game.b.v[b & 1] = (s16)b; return game.b.x - old.x + game.mode * 100 + old.v[0] / 256; }
/* 15 arrays of arrays of structures passed on */
static int sum_row(const B row[2]) { return row[0].x + row[1].y; } static void put_row(B (*rows)[2], int at, int v) { rows[at][1].y = v; rows[at]->x = -v; }
static s32 t15(s32 a, s32 b) { B k[3][2] = {{{1, 2}, {3, 4}}, {{5, 6}}}; put_row(k, (u32)a % 3, b & 255); return sum_row(k[0]) + sum_row(k[1]) * 3 + sum_row(k[2]) * 5; }
/* 16 a generic min by size and compare */
static int cmp_int(const void *x, const void *y) { int p = *(const int *)x, q = *(const int *)y; return (p > q) - (p < q); }
static s32 t16(s32 a, s32 b) { int v[6] = {a, b, 5, a ^ b, -3, 1 << (a & 15)}; qsort(v, 6, sizeof(int), cmp_int); int lo = 0, hi = 5, want = 5; while (lo < hi) { int mid = (lo + hi) / 2; if (v[mid] < want) lo = mid + 1; else hi = mid; } return lo * 1000 + v[0] / 7 + v[5] / 9; }
static s32 (*const all[])(s32, s32) = {t0, t1, t2, t3, t4, t5, t6, t7, t8, t9, t10, t11, t12, t13, t14, t15, t16};
static s32 every(s32 w, s32 a, s32 b) { return all[w](a, b); }
const int piece_counts[] = {17, 0, 0, 0, 0};
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod) { (void)on_int; hh = from; mod->api = MEMORIES_MOD_API; return hh->hook(hh, (void *)Color_HslToBgr555Pixel, (void *)every, NULL); }
