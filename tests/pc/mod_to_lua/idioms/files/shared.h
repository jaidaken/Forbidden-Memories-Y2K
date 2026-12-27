#ifndef SHARED_H
#define SHARED_H
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>
typedef struct Pet { const char *name; int age; void (*feed)(struct Pet *self, int food); struct Pet *friend_; } Pet;
extern const MemoriesModHost *hh;
extern Pet pets[3];
extern int total;
extern void (*on_change)(const char *what, int value);
int pets_oldest(void);
Pet *pets_find(const char *name);
void journal_add(const char *format, ...);
static inline int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int calls;
static inline int counted(int v) { calls++; return v + calls; }
#endif
