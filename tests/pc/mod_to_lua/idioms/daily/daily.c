/* What C is written like every day, a piece a line: run natively and converted, as the pieces of ../pieces are (run.c). */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *hh;
/* 0 opaque handles, void * round trips */
typedef struct { int n; void *user; } Handle;
static int use(void *p) { Handle *h = p; return ++h->n + *(int *)h->user; }
static s32 p0(s32 a, s32 b) { int x = b & 255; Handle h = {a & 15, &x}; void *v = &h; int r = use(v); x += 3; return r * 100 + use(v) + h.n; }
/* 1 a callback with its context */
typedef void (*Visit)(int value, void *context);
static void each(const int *v, int n, Visit f, void *c) { for (int i = 0; i < n; i++) f(v[i], c); }
static void sum(int value, void *context) { *(int *)context += value; }
struct Acc { int min, max; };
static void bounds(int value, void *context) { struct Acc *k = context; if (value < k->min) k->min = value; if (value > k->max) k->max = value; }
static s32 p1(s32 a, s32 b) { int v[4] = {a & 63, b & 63, 7, -2}, total = 0; struct Acc k = {999, -999}; each(v, 4, sum, &total); each(v, 4, bounds, &k); return total * 10000 + k.min * 100 + k.max; }
/* 2 bit set */
static u32 set_[2];
static bool has(int i) { return set_[i >> 5] >> (i & 31) & 1; }
static void put_(int i, bool on) { if (on) set_[i >> 5] |= 1u << (i & 31); else set_[i >> 5] &= ~(1u << (i & 31)); }
static s32 p2(s32 a, s32 b) { put_(a & 63, b & 1); put_(b & 63, true); int n = 0; for (int i = 0; i < 64; i++) n += has(i) * (i + 1); return n; }
/* 3 stack machine with function results as conditions */
static int stack[8], top;
static bool push(int v) { return top < 8 && (stack[top++] = v, true); }
static int pop(void) { return top ? stack[--top] : 0; }
static s32 p3(s32 a, s32 b) { top = 0; push(a & 99), push(b & 99); if (push(3) && !push(4) || pop() == 4) push(pop() * pop()); while (top > 1) push(pop() - pop()); return pop(); }
/* 4 string building by hand, itoa */
static char *itoa_(int v, char *out) { char t[12]; int n = 0; unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v; do t[n++] = '0' + u % 10; while (u /= 10); if (v < 0) *out++ = '-'; while (n) *out++ = t[--n]; *out = 0; return out; }
static s32 p4(s32 a, s32 b) { char s[40]; char *e = itoa_(a, s); *e++ = ','; e = itoa_(b, e); hh->log(hh, "%s", s); return (s32)(e - s) * 7 + s[1]; }
/* 5 swap, reverse, palindromes */
static void reverse(char *s) { char *e = s + strlen(s); while (s < --e) { char t = *s; *s++ = *e; *e = t; } }
static s32 p5(s32 a, s32 b) { char s[16]; snprintf(s, sizeof s, "%d", a & 0xFFFFF); reverse(s); return atoi(s) + (s[0] == '0') + b % 3; }
/* 6 matrix by value in a struct */
typedef struct { s32 m[2][2]; } Mat;
static Mat mul(Mat x, Mat y) { Mat r; for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { r.m[i][j] = 0; for (int k = 0; k < 2; k++) r.m[i][j] += x.m[i][k] * y.m[k][j]; } return r; }
static s32 p6(s32 a, s32 b) { Mat f = {{{1, 1}, {1, 0}}}, r = {{{1, 0}, {0, 1}}}; for (int n = a & 31; n; n >>= 1) { if (n & 1) r = mul(r, f); f = mul(f, f); } return r.m[0][1] + b % 2; }
/* 7 switch on chars, nested switch, default in the middle */
static s32 p7(s32 a, s32 b) { static const char ops[] = "+-*/%x"; s32 y = b % 50 | 1, x = a % 1000; switch (ops[(u32)a % 6]) { case '+': return x + y; case '-': x -= y; break; default: x = -1; break; case '*': x *= y; /* fall */ case '/': switch (y & 3) { case 1: x /= y; break; case 3: x++; } break; case '%': x %= y; } return x; }
/* 8 static local arrays, sentinel tables, pointers compared */
static s32 p8(s32 a, s32 b) { static int seen[4], *last; int *now = &seen[a & 3]; int r = last == now; last = now; ++*now; return r * 1000 + seen[b & 3] + (last != NULL) + (now - seen); }
/* 9 unions of a color */
static s32 p9(s32 a, s32 b) { union { u32 all; struct { u8 r, g, b, a; } part; } c; c.all = (u32)a; c.part.g = (u8)b; c.part.a ^= c.part.r; return (s32)c.all; }
/* 10 fixed point with shifts of negatives, rounding */
#define FMUL(x, y) ((s32)(((s64)(x) * (y) + 0x800) >> 12))
static s32 p10(s32 a, s32 b) { s32 x = a % 100000, y = b % 100000; return FMUL(x, y) + (x >> 3) - (y / 8) + (-x >> 1); }
/* 11 do {} while with continue, comma for */
static s32 p11(s32 a, s32 b) { int i = 0, j, n = 0; do { if (i & 1) continue; n += i; } while (++i < (a & 7)); for (i = 0, j = 10; i < j; i++, j -= b & 1) n += j; return n; }
/* 12 returning a pointer into a table or NULL, chained arrows */
typedef struct Node { int v; struct Node *l, *r; } Node;
static Node pool[8]; static int pools;
static Node *insert(Node *t, int v) { if (!t) { t = &pool[pools++]; t->v = v; t->l = t->r = NULL; } else if (v < t->v) t->l = insert(t->l, v); else if (v > t->v) t->r = insert(t->r, v); return t; }
static int depth(const Node *t) { if (!t) return 0; int l = depth(t->l), r = depth(t->r); return 1 + (l > r ? l : r); }
static s32 p12(s32 a, s32 b) { Node *t = NULL; pools = 0; for (int i = 0; i < 8; i++) t = insert(t, ((a >> i) ^ (b >> (2 * i))) & 31); return depth(t) * 100 + (t->l && t->l->r ? t->l->r->v : -1) + pools; }
/* 13 double, float conversions */
static s32 p13(s32 a, s32 b) { double d = a / 7.0; float f = b / 3.0f; int r = (int)(d - f) % 1000; return r + (int)(f * 0.5) % 77 + (d > f) + (int)((float)(a & 0xFFFFFF) / 255); }
/* 14 ternary lvalue through pointer, compound on it */
static s32 p14(s32 a, s32 b) { s32 x = a & 7, y = b & 7; s32 *big = x > y ? &x : &y; *big *= 10; (*(a & 1 ? &x : &y))--; return x * 100 + y; }
/* 15 variadic own sum? va_arg */
static s32 p15(s32 a, s32 b) { u8 k[4] = {(u8)a, (u8)(a >> 8), (u8)b, (u8)(b >> 8)}; u16 crc = 0xFFFF; for (size_t i = 0; i < sizeof k; ++i) { crc ^= k[i]; for (int j = 8; j--;) crc = crc & 1 ? crc >> 1 ^ 0xA001 : crc >> 1; } return crc; }
/* 16 const struct tables by enum with designators */
enum { RED, GREEN, BLUE, COLORS };
static const struct { const char *name; u32 rgb; } colors[COLORS] = {[BLUE] = {"blue", 0xFF}, [RED] = {"red", 0xFF0000}, [GREEN] = {.rgb = 0xFF00, .name = "green"}};
static s32 p16(s32 a, s32 b) { const int i = (u32)a % COLORS; hh->log(hh, "%-6s|%06X|%.2s", colors[i].name, colors[i].rgb & (u32)b, colors[(i + 1) % COLORS].name); return (s32)strlen(colors[i].name); }
/* 17 early out loops with flags, labeled continue by goto */
static s32 p17(s32 a, s32 b) { int found = 0; for (int i = 2; i < 40; i++) { for (int j = 2; j * j <= i; j++) if (i % j == 0) goto next; if (i > (a & 31) && ++found > (b & 3)) return i; next:; } return -found; }
/* 18 time: frames to mm:ss, padding */
static const char *clock_text(unsigned frames) { static char t[2][10]; static int w; w ^= 1; snprintf(t[w], sizeof t[w], "%02u:%02u.%u", frames / 3600, frames / 60 % 60, frames % 60 / 6); return t[w]; }
static s32 p18(s32 a, s32 b) { hh->log(hh, "%s to %s", clock_text(a & 0xFFFF), clock_text(b & 0xFFFF)); return 0; }
/* 19 struct copies in arrays, insertion sort */
typedef struct { s16 key; char tag; } Rec;
static s32 p19(s32 a, s32 b) { Rec r[5]; for (int i = 0; i < 5; i++) r[i].key = (s16)(a >> i * 3), r[i].tag = "abcde"[i]; for (int i = 1; i < 5; i++) { Rec t = r[i]; int j = i; for (; j > 0 && r[j - 1].key > t.key; j--) r[j] = r[j - 1]; r[j] = t; } char s[6] = {0}; for (int i = 0; i < 5; i++) s[i] = r[i].tag; hh->log(hh, "%s", s); return r[b & 3].key; }
/* 20 function that returns a function */
static int inc(int x) { return x + 1; } static int dbl(int x) { return x * 2; }
static int (*pick(int w))(int) { return w ? dbl : inc; }
static s32 p20(s32 a, s32 b) { int (*f)(int) = pick(a & 1); return f(pick(b & 1)(a & 0xFFF)) + (f == dbl) + (pick(0) != inc); }
/* 21 arrays of pointers to structs, sorting them */
static int by_n(const void *x, const void *y) { return (*(Handle *const *)x)->n - (*(Handle *const *)y)->n; }
static s32 p21(s32 a, s32 b) { Handle h[3] = {{a & 63}, {b & 63}, {30}}, *p[3] = {h, h + 1, h + 2}; if (p[0]->n > p[1]->n) { Handle *t = p[0]; p[0] = p[1]; p[1] = t; } p[0]->n += 100; return h[0].n * 1000 + h[1].n + (int)(p[0] - h); }
/* 22 bool arithmetic, !!, ~ */
static s32 p22(s32 a, s32 b) { bool x = a & 4, y = !!(b & 2); x ^= y; x += 1; y = x && !y; return (x << 3 | y << 2) + ~a + -(!b) + (x == true); }
/* 23 unsigned loops down */
static s32 p23(s32 a, s32 b) { u32 n = 0; for (u32 i = (u32)a & 15; i-- > 0;) n = n * 3 + i; for (u8 c = 250; c > 9; c += 3) n ^= c; return (s32)n + b % 2; }
/* 24 memmove inside a text, inserting a char */
static s32 p24(s32 a, s32 b) { char s[24] = "deck of cards"; int at = (u32)a % 13; memmove(s + at + 1, s + at, strlen(s + at) + 1); s[at] = '_'; s[at + 3] ^= 0; hh->log(hh, "%s %d", s, (int)strlen(s)); return b & 1; }
/* 25 macro with do while, stringize */
#define SWAP(t, x, y) do { t tmp = x; x = y; y = tmp; } while (0)
#define SHOW(e) hh->log(hh, #e " = %d", (int)(e))
static s32 p25(s32 a, s32 b) { if (a > b) SWAP(s32, a, b); else SHOW(a + 1 > 0); SHOW(a <= b); return a / 2 - b / 2; }
/* 26 game pointers walked and compared */
static s32 p26(s32 a, s32 b) { TestRecord *r = &gTest_aRecords[a & 3], *e = r + 2; s32 n = 0; for (; r < e; r++) { r->list[b & 3] += (u16)n; n += r->list[1] - r->at[0].y; } return n + (s32)(e - gTest_aRecords); }
/* 27 nested ?: with assignments and side effects in args */
static int log_(int x) { static int n; hh->log(hh, "%d:%d", ++n, x); return x; }
static s32 p27(s32 a, s32 b) { int k = 0; int r = a & 1 ? log_(k++) + log_(k++) : (b & 1) ? log_(k = 5) : (k -= 2, log_(k)); return r * 10 + k + (log_(1) && log_(0) && log_(2)); }
/* 28 long long, abs, min */
static s32 p28(s32 a, s32 b) { long long t = (long long)a * b; unsigned long long u = (unsigned long long)t; return (s32)(t % 1000003) + abs(a % 1000) + (s32)(u >> 60) + (t < 0 ? -1 : t > 0); }
/* 29 two dimensional char maps with row pointers */
static s32 p29(s32 a, s32 b) { static const char map[3][6] = {"#..#.", "..##.", "#...#"}; int n = 0; for (int y = 0; y < 3; y++) { const char *row = map[y]; for (int x = 0; row[x]; x++) n = n * 2 + (row[x] == '#' && (x ^ y) != (a & 7)); } return n + (map[b & 1][2] == '.'); }
static s32 (*const all[])(s32, s32) = {p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15, p16, p17, p18, p19, p20, p21, p22, p23, p24, p25, p26, p27, p28, p29};
static s32 every(s32 w, s32 a, s32 b) { return all[w](a, b); }
const int piece_counts[] = {30, 0, 0, 0, 0};
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod) { (void)by_n; hh = from; mod->api = MEMORIES_MOD_API; return hh->hook(hh, (void *)Color_HslToBgr555Pixel, (void *)every, NULL); }
