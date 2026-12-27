/* Each file's pieces take a function of the game's; one of them is wrapped, the others replaced. */
#include "pieces.h"
#include "pc/mods/modapi.h"

s32 Pieces_Numbers(s32 which, s32 a, s32 b);
s32 Pieces_Memory(s32 which, s32 a, s32 b);
s32 Pieces_Control(s32 which, s32 a, s32 b);
s32 Pieces_Texts(s32 which, s32 a, s32 b);
void Pieces_ControlHost(const MemoriesModHost *from);
int Pieces_TextsHost(const MemoriesModHost *from);
int Pieces_Review(const MemoriesModHost *from);

const int piece_counts[] = {28, 15, 9, 8, 25}; /* numbers.c, memory.c, control.c, texts.c, review.c */
static const MemoriesModHost *host;
static void *original;
static int percent = 50;

static s32 control(s32 which, s32 a, s32 b)
{
    if (which == 100) return ((s32 (*)(s32, s32, s32))original)(a, b, 1) + 1;
    return Pieces_Control(which, a, b);
}
static void damage(MemoriesModEvent *event)
{
    if (event->phase != MEMORIES_BEFORE) return;
    event->b = event->b * percent / 100;
    if (event->b > 3000) {
        event->handled = 1;
        event->result = 1;
    }
}
static void counted(MemoriesModEvent *event)
{
    if (event->phase == MEMORIES_AFTER) host->log(host, "fusion %d %d made %d", event->a, event->b, event->result);
}
static void frame(void) { percent = percent == 50 ? 75 : 50; }

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    if (from->api < 4) return 0;
    host = from;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    Pieces_ControlHost(from);
    return Pieces_TextsHost(from) && Pieces_Review(from) && host->hook(host, (void *)Color_HslToBgr555Pixel, (void *)Pieces_Numbers, NULL) &&
        host->hook(host, (void *)DisplayObject_StepToward, (void *)Pieces_Memory, NULL) &&
        host->hook(host, (void *)Model_SeparateViewFromSlots, (void *)control, &original) &&
        host->hook(host, (void *)SD_EnqueueCdFade, (void *)Pieces_Texts, NULL) &&
        host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, damage) && host->subscribe(host, MEMORIES_EVENT_FUSION, 2, counted);
}
