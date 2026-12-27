/* Texts that are literals here and arrays there, a piece a line (as daily.c). */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *hh;
/* 0 a text field copied with its structure, then changed by its characters elsewhere */
typedef struct { char name[12]; int n; } Tag;
static Tag tags[3] = {{"alpha", 1}, {"beta", 2}};
static s32 r0(s32 a, s32 b) { Tag t = tags[a & 1]; tags[2] = t; snprintf(t.name, sizeof t.name, "%s%d", tags[b & 1].name, b & 7); tags[a & 1].name[0] ^= 32; hh->log(hh, "%s %s %s", t.name, tags[2].name, tags[a & 1].name); return t.n; }
/* 1 a pointer that is a literal, then an array, then NULL */
static s32 r1(s32 a, s32 b) { char own[16]; const char *p = "literal"; if (a & 1) { snprintf(own, sizeof own, "own %d", b & 63); p = own; } if (a & 2) p = NULL; hh->log(hh, "%s", p ? p : "none"); return p ? (s32)strlen(p) + p[1] : 0; }
/* 2 text given back through two functions and a table */
static const char *side(int s) { return s ? "you" : "cpu"; }
static const char *verb(int n) { static const char *const v[] = {"hits", "misses", ""}; return v[n % 3]; }
static const char *longer(const char *x, const char *y) { return strlen(x) >= strlen(y) ? x : y; }
static s32 r2(s32 a, s32 b) { const char *t = longer(side(a & 1), verb(b & 7)); return t[0] * 256 + (t == NULL) + (s32)strlen(longer(t, "abcd")); }
/* 3 a text passed on and written by the one who gets it */
static void upper(char *s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32; }
static char *skip(char *s) { while (*s == ' ') s++; return s; }
static s32 r3(s32 a, s32 b) { char s[20]; snprintf(s, sizeof s, "  key%d ", a & 15); char *k = skip(s); upper(k); k[strlen(k) - 1] = b & 1 ? '!' : '\0'; hh->log(hh, "[%s]", k); return (s32)(k - s) + (strcmp(k, "KEY7") == 0); }
/* 4 texts through function pointers, kept in a structure */
typedef struct { const char *(*name)(int); void (*show)(const char *text, int n); } View;
static void plain(const char *text, int n) { hh->log(hh, "%s/%d", text, n); }
static void short_(const char *text, int n) { char s[4]; strncpy(s, text, 3); s[3] = 0; hh->log(hh, "%s:%d", s, n); }
static const View views[] = {{side, plain}, {verb, short_}};
static s32 r4(s32 a, s32 b) { const View *v = &views[a & 1]; const char *t = v->name(b & 3); v->show(t, b & 255); views[b & 1].show("direct", 1); return t[0]; }
/* 5 comparing, choosing, sorting an array of names */
static s32 r5(s32 a, s32 b) { const char *n[4] = {"mage", "imp", "orc", "elf"}; for (int i = 0; i < 3; i++) for (int j = 0; j < 3 - i; j++) if (strcmp(n[j], n[j + 1]) > 0) { const char *t = n[j]; n[j] = n[j + 1]; n[j + 1] = t; } n[a & 3] = side(b & 1); s32 h = 0; for (int i = 0; i < 4; i++) h = h * 31 + n[i][0] + n[i][1]; return h; }
/* 6 a table of texts filled at run time */
static char slots[3][10]; static int slot;
static const char *keep(const char *t) { snprintf(slots[slot], sizeof slots[0], "%s", t); t = slots[slot]; slot = (slot + 1) % 3; return t; }
static s32 r6(s32 a, s32 b) { const char *x = keep(side(a & 1)), *y = keep("another long text"); slots[b % 3 < 0 ? 0 : b % 3][0] = 'X'; hh->log(hh, "%s %s", x, y); return (s32)strlen(y); }
/* 7 bytes and texts: u8 names of the game's */
static s32 r7(s32 a, s32 b) { const u8 *t = gTest_abText; int n = 0; while (t[n] && n < 12) n++; char s[14]; for (int i = 0; i < n; i++) s[i] = (char)t[i]; s[n] = 0; hh->log(hh, "%s", s); gTest_abText[(u32)a % 12] = 'a' + (b & 15); return n; }
/* 8 a text that is part of a macro and pasted literals */
#define TITLE "Deck"
#define PATH(x) TITLE "/" #x ".txt"
static s32 r8(s32 a, s32 b) { const char *p = a & 1 ? PATH(one) : PATH(two); char s[24]; strcpy(s, p); s[4] = b & 1 ? '-' : s[4]; hh->log(hh, "%s", s); return (s32)(sizeof(TITLE) + strlen(s)); }
/* 9 structures with a text pointer, assigned from arrays that live */
typedef struct { const char *text; u32 color; } Line;
static Line lines[4]; static char buffers[4][16];
static void put_line(int at, const char *text, u32 color) { lines[at].text = text; lines[at].color = color; }
static s32 r9(s32 a, s32 b) { snprintf(buffers[a & 3], 16, "n%d", b & 31); put_line(a & 3, buffers[a & 3], (u32)b); put_line(b & 3, side(a & 1), 5); s32 n = 0; for (int i = 0; i < 4; i++) if (lines[i].text) { n += lines[i].text[0]; hh->log(hh, "%d %s", i, lines[i].text); } return n; }
/* 10 empty checks in every form */
static s32 r10(s32 a, s32 b) { char s[8] = ""; if (a & 1) strcpy(s, "x"); int e = !s[0] + !*s * 2 + (s[0] == '\0') * 4 + (strlen(s) == 0) * 8 + (strcmp(s, "") == 0) * 16; if (b & 1) s[0] = 0; return e * 2 + (*s != 0); }
/* 11 a char function pointer map */
static char rot(char c) { return c >= 'a' && c <= 'z' ? 'a' + (c - 'a' + 13) % 26 : c; }
static char same_(char c) { return c; }
static void map_(char *s, char (*f)(char)) { for (int i = 0; s[i]; i++) s[i] = f(s[i]); }
static s32 r11(s32 a, s32 b) { char s[] = "hello there"; map_(s, a & 1 ? rot : same_); if (b & 1) map_(s + 6, rot); hh->log(hh, "%s", s); return (s32)sizeof s; }
/* 12 tokens cut by a separator, pointers kept into the text */
static s32 r12(s32 a, s32 b) { char s[32]; char *part[4]; int n = 0; snprintf(s, sizeof s, "%d,%d,%d", a & 99, b & 99, 7); for (char *p = s; p && n < 4;) { part[n++] = p; p = strchr(p, ','); if (p) *p++ = 0; } s32 sum = 0; for (int i = 0; i < n; i++) sum = sum * 100 + atoi(part[i]); *part[1] = '9'; return sum + atoi(part[1]); }
/* 14 copies through void pointers and sizes */
static void copy_(void *to, const void *from, size_t n) { u8 *t = to; const u8 *f = from; while (n--) *t++ = *f++; }
static s32 r14(s32 a, s32 b) { s32 x[3] = {a, b, 3}, y[3] = {0}; copy_(y, x, sizeof(s32) * 2); u16 h; copy_(&h, &y[1], sizeof h); return y[0] / 2 + h; }
/* 15 a static table with functions and texts by name lookup */
static int do_add(const char *arg, int v) { return v + atoi(arg); } static int do_len(const char *arg, int v) { return v * (int)strlen(arg); } static int do_neg(const char *arg, int v) { (void)arg; return -v; }
static const struct { char name[5]; int (*run)(const char *, int); } verbs[] = {{"add", do_add}, {"len", do_len}, {"neg", do_neg}};
static s32 r15(s32 a, s32 b) { static const char *const script[] = {"add 12", "len xyz", "neg", "bad 1", "add -3"}; int v = b & 1023; for (int i = 0; i < 3; i++) { char word[5] = {0}; const char *s = script[(u32)(a >> i * 2) % 5], *arg; int n = 0; while (s[n] && s[n] != ' ' && n < 4) word[n] = s[n], n++; arg = s[n] ? s + n + 1 : ""; for (size_t k = 0; k < sizeof verbs / sizeof *verbs; k++) if (!strcmp(verbs[k].name, word)) v = verbs[k].run(arg, v); } return v; }
/* 16 log levels by an enum, a prefix built once */
static void note(int level, const char *format, ...) { char s[64]; int n = snprintf(s, sizeof s, "%c ", "DIWE"[level & 3]); va_list v; va_start(v, format); vsnprintf(s + n, sizeof s - n, format, v); va_end(v); hh->log(hh, "%s", s); }
static s32 r16(s32 a, s32 b) { note(a & 3, "%s took %d of %u", side(b & 1), b, (u32)a & 0xFFFF); return 0; }
/* 17 numbers with separators, right aligned */
static s32 r17(s32 a, s32 b) { char t[16]; int at = 15, n = 0; u32 v = (u32)a; t[at] = 0; do { if (n && n % 3 == 0) t[--at] = '.'; t[--at] = (char)('0' + v % 10); v /= 10; n++; } while (v); hh->log(hh, "%14s|%-14s|", t + at, &t[at]); return at + b % 2; }
static s32 (*const all[])(s32, s32) = {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, r12, r14, r15, r16, r17};
static s32 every(s32 w, s32 a, s32 b) { return all[w](a, b); }
const int piece_counts[] = {17, 0, 0, 0, 0};
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod) { hh = from; mod->api = MEMORIES_MOD_API; return hh->hook(hh, (void *)Color_HslToBgr555Pixel, (void *)every, NULL); }
