/* Looks through the game's records by their pointers, marks some of them and shows what it found. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
typedef int (*Test)(const TestRecord *record);
static const MemoriesModHost *host;
static s32 (*fade)(s32, s32, s32);
static int found[4], frames;
static TestRecord *watched;

static int is_low(const TestRecord *record) { return record->low < 8; }
static int is_negative(const TestRecord *record) { return record->a < 0 || record->c < 0; }
static int is_far(const TestRecord *record) { return record->at[0].x - record->at[1].x > 500 || record->at[1].y > record->at[0].y; }
static int is_marked(const TestRecord *record) { return (record->list[0] & 0x8000) != 0; }
static const Test tests[4] = {is_low, is_negative, is_far, is_marked};

static TestRecord *nth(int n)
{
    TestRecord *r = gTest_pFirst;
    while (r && n--) r = r->next;
    return r;
}
static int count(Test test)
{
    const TestRecord *r;
    int n = 0;
    for (r = gTest_pFirst; r; r = r->next) n += test(r);
    return n;
}
static void mark(TestRecord *record, int on)
{
    if (!record) return;
    record->list[0] = on ? record->list[0] | 0x8000 : record->list[0] & 0x7FFF;
    record->middle += 3;
    record->at[on & 1].x ^= 0x55;
}
static s32 my_fade(s32 a, s32 b, s32 c)
{
    TestRecord *r = nth(a & 3);
    if (r && tests[b & 3](r)) mark(r, c & 1);
    if (watched) watched->d += b;
    watched = r;
    return fade(a, b, c) + (r ? r->high % 100 : 0);
}
static void unlink_third(void)
{
    TestRecord *second = nth(1);
    if (second && second->next) {
        TestRecord *third = second->next;
        second->next = third->next;
        third->next = gTest_pFirst;
        gTest_pFirst = third;
    }
}
static void frame(void)
{
    int i;
    if (++frames % 8) return;
    for (i = 0; i < 4; i++) found[i] = count(tests[i]);
    if (frames % 64 == 0) unlink_third();
    nth(frames >> 3 & 3)->list[1 + (frames >> 5 & 1)]++;
    gTest_adwNumbers[frames >> 3 & 7] = found[0] * 1000 + found[1] * 100 + found[2] * 10 + found[3];
}
static void overlay(void)
{
    const TestRecord *r;
    char line[80];
    int y = 12;
    for (r = gTest_pFirst; r != NULL; r = r->next, y += 10) {
        snprintf(line, sizeof line, "%d: %d %u %d <%u,%u,%u> %d,%d%s", (int)(r - gTest_aRecords), r->a, r->b, r->c, r->low, r->middle, r->high, r->at[1].x, r->at[1].y,
                r == watched ? " *" : "");
        host->draw_text(host, 4, y, line, is_marked(r) ? 0xFF8080 : 0xFFFFFF, 1);
    }
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->overlay = overlay;
    return host->hook(host, (void *)SD_EnqueueCdFade, (void *)my_fade, (void **)&fade);
}
