/* Button sequences: a ring of what was pressed, compared from its end with a table; each sequence runs its function. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <string.h>
#define RING 16
#define U 0x10
#define R 0x20
#define D 0x40
#define L 0x80
static const MemoriesModHost *host;
static struct { u16 button; u32 when; } ring[RING];
static u8 at;
static u32 now;
static int uses[4], slow;
static u16 before;

static void rich(int n) { gTest_adwNumbers[0] += 100 * n; }
static void poor(int n) { gTest_adwNumbers[0] = n ? gTest_adwNumbers[0] / 2 : 0; }
static void flip(int n) { gTest_wFlags ^= 0xFFFF >> (n & 7); slow = 30; }
static void rename_(int n) { char *text = (char *)gTest_abText; text[n % 18] = text[n % 18] == ' ' ? '-' : ' '; }
static const struct Cheat { u16 keys[6]; u8 length; void (*run)(int n); const char *name; } cheats[] = {
    {{U, U, D, D}, 4, rich, "rich"}, {{L, R, L}, 3, poor, "poor"}, {{U, R, D, L}, 4, flip, "flip"}, {{D, D}, 2, rename_, "rename"},
};
static int matches(const struct Cheat *cheat)
{
    int i, place;
    u32 last = now;
    for (i = cheat->length - 1, place = at - 1; i >= 0; i--, place--) {
        const int slot = place & (RING - 1);
        if (ring[slot].button != cheat->keys[i]) return 0;
        if (last - ring[slot].when > 40) return 0;
        last = ring[slot].when;
    }
    return 1;
}
static void pressed(u16 button)
{
    size_t i, best = sizeof cheats / sizeof *cheats;
    ring[at].button = button;
    ring[at].when = now;
    at = (at + 1) % RING;
    for (i = 0; i < sizeof cheats / sizeof *cheats; i++) {
        if (!matches(&cheats[i])) continue;
        if (best == sizeof cheats / sizeof *cheats || cheats[i].length > cheats[best].length) best = i;
    }
    if (best == sizeof cheats / sizeof *cheats) return;
    (*cheats[best].run)(++uses[best]);
    host->log(host, "%s for the %d. time: %d, %04X", cheats[best].name, uses[best], gTest_adwNumbers[0], gTest_wFlags);
}
static void frame(void)
{
    u16 pad, bit;
    now++;
    if (slow) { slow--; if (now & 1) return; }
    pad = host->pad(host, 0);
    for (bit = 1; bit; bit <<= 1) if (pad & ~before & bit & (U | R | D | L)) pressed(bit);
    before = pad;
}
static void reset(void) { memset(ring, 0, sizeof ring), at = 0; }
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->reset = reset;
    return 1;
}
