/* A mod of two files and a header: what they have of each other, and names that each has for itself. */
#include "shared.h"
const MemoriesModHost *hh;
int total;
void (*on_change)(const char *what, int value);
static int count = 5;
static char last[24];
static void changed(const char *what, int value) { count++; snprintf(last, sizeof last, "%s=%d", what, value); }
static s32 m0(s32 a, s32 b) { on_change = b & 1 ? changed : NULL; pets[a & 1].feed(&pets[a & 1], b & 7); return total * 100 + count + (s32)strlen(last); }
static s32 m1(s32 a, s32 b) { Pet *p = pets_find(a & 1 ? "Mokuba" : "Kuri"); int old = pets_oldest(); if (!p) return -old; p->friend_ = b & 1 ? p : &pets[b & 1]; return p->friend_->age * 10 + old + (p->friend_ == p); }
static s32 m2(s32 a, s32 b) { journal_add("%s is %d (%c)", pets[(u32)a % 3].name, clamp(a, -5, 50), 'a' + (b & 7)); return counted(b & 15) + counted(1); }
int scores[4] = {1, 2, 3, 4};
static Pet *const favorite = &pets[2];
int pets_misc(int n);
static s32 m3(s32 a, s32 b) { return pets_misc(a & 15) + scores[3] * 7 + favorite->age + favorite->friend_->age + (b & 1); }
static s32 (*const all[])(s32, s32) = {m0, m1, m2, m3};
static s32 every(s32 w, s32 a, s32 b) { return all[w](a, b); }
const int piece_counts[] = {4, 0, 0, 0, 0};
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod) { hh = from; mod->api = MEMORIES_MOD_API; return hh->hook(hh, (void *)Color_HslToBgr555Pixel, (void *)every, NULL); }
