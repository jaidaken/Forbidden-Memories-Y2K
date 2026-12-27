/* Remembers what was fused and paints it: three hooks, one of which calls the hooked function again. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#define KEPT 16
typedef struct { s16 first, second, made; u16 times; } Fusion;
static const MemoriesModHost *host;
static Fusion kept[KEPT];
static s32 (*hsl)(s32, s32, s32);
static s32 (*toward)(s32, s32, s32);
static s32 (*view)(s32, s32, s32);
static int deep;

static Fusion *remember(s32 a, s32 b)
{
    Fusion *f, *oldest = kept;
    for (f = kept; f < kept + KEPT; f++) {
        if (f->first == (s16)a && f->second == (s16)b) return f;
        if (f->times < oldest->times) oldest = f;
    }
    oldest->first = (s16)a, oldest->second = (s16)b, oldest->times = 0;
    return oldest;
}
static s32 my_hsl(s32 h, s32 s, s32 l)
{
    s32 made = hsl(h, s, l);
    Fusion *f = remember(h, s);
    if (f->times++ == 0) f->made = (s16)made;
    return f->times & 1 ? made : f->made;
}
static s32 my_toward(s32 from, s32 to, s32 step)
{
    if (step > 1 && deep < 3) {
        s32 half;
        deep++;
        half = DisplayObject_StepToward(from, to, step / 2);
        deep--;
        return half + (step & 1);
    }
    return toward(from, to, step) - deep;
}
static s32 my_view(s32 a, s32 b, s32 c)
{
    remember(a, b)->times += 2;
    gTest_wFlags ^= (u16)(1 << (a & 15));
    return view(a, b, c) + remember(b, c)->times;
}
static void damage(MemoriesModEvent *event)
{
    if (event->phase == MEMORIES_AFTER) { gTest_adwNumbers[event->a & 7] = event->result; return; }
    if (remember(event->a, event->b % 7)->times > 3) event->handled = 1, event->result = 4000;
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API;
    if (!host->hook(host, (void *)Color_HslToBgr555Pixel, (void *)my_hsl, (void **)&hsl)) return 0;
    if (!host->hook(host, (void *)DisplayObject_StepToward, (void *)my_toward, (void **)&toward)) return 0;
    host->hook(host, (void *)Model_SeparateViewFromSlots, (void *)my_view, (void **)&view);
    return host->subscribe(host, MEMORIES_EVENT_DAMAGE, 3, damage);
}
