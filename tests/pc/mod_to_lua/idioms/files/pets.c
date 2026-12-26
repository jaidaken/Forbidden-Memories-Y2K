#include "shared.h"
#include <stdarg.h>
static int count;
static void feed(Pet *self, int food) { self->age += food / 2; total += food; count += counted(food); if (on_change) on_change(self->name, self->age); if (self->friend_ && food > 1) self->friend_->feed(self->friend_, food - 2); }
static void refuse(Pet *self, int food) { (void)food; journal_add("%s wants none of %d", self->name, food); }
Pet pets[3] = {{"Kuri", 3, feed, &pets[1]}, {"Mokuba", 4, feed, NULL}, {.name = "Raigeki", .feed = refuse, .friend_ = pets}};
int pets_oldest(void) { int i, best = 0; for (i = 1; i < 3; i++) if (pets[i].age > pets[best].age) best = i; count++; return best * 10 + count % 10; }
Pet *pets_find(const char *name) { for (Pet *p = pets; p < pets + 3; p++) if (!strcmp(p->name, name)) return p; return NULL; }
static char journal[3][40]; static int at;
void journal_add(const char *format, ...) { va_list v; va_start(v, format); vsnprintf(journal[at], sizeof journal[0], format, v); va_end(v); hh->log(hh, "%d: %s", at, journal[at]); at = (at + 1) % 3; }
extern int scores[4];
static int *best_score = NULL, **to_best = &best_score;
static struct Ring { struct Ring *next, *prev; int v; } ring = {&ring, &ring, 7};
static struct Ring links[2] = {{&links[1], &ring, 1}, {&links[0], links, 2}};
int pets_misc(int n) { if (!best_score) best_score = &scores[2]; (*to_best)[1] += n; ++*best_score; return ring.next->prev->v * 100 + links[n & 1].next->v * 10 + links[1].prev->v + scores[2]; }
