/* What the pieces and tests/pc/mod_to_lua/run.c share: the "game" they work on. */
#ifndef PIECES_H
#define PIECES_H
#include "types.h"
#include "port_ptr.h"

typedef struct TestRecord {
    s16 a;
    u8 b;
    s8 c;
    s32 d;
    struct TestRecord *G32 next;
    u32 low : 5, middle : 9, high : 18;
    u16 list[4];
    struct { s16 x, y; } at[2];
} TestRecord;
typedef struct { s16 x, y; u16 w, h; } TestRect;

#define RECORDS 6
extern TestRecord gTest_aRecords[RECORDS];
extern TestRecord *G32 gTest_pFirst;
extern u16 gTest_wFlags;
extern s8 gTest_bSigned;
extern s32 gTest_adwNumbers[8];
extern u8 gTest_abText[32];

/* Functions of the game's by name; what they do here is run.c's. */
s32 Ai_FindFavorableFieldTarget(TestRect *rect);
TestRecord *ModelEffect_GetCoefficient(s32 index);
void BuildDeck_AddCard(TestRecord *record, s32 amount);
int Cards_MonsterEffects(int id, const TestRecord **out);
s32 MonsterEffects_AiBattleEdge(s32 a, s32 b, s32 c);

/* The hooked ones: each piece of a file is one `which`. */
s32 Color_HslToBgr555Pixel(s32 which, s32 a, s32 b);
s32 DisplayObject_StepToward(s32 which, s32 a, s32 b);
s32 Model_SeparateViewFromSlots(s32 which, s32 a, s32 b);
s32 SD_EnqueueCdFade(s32 which, s32 a, s32 b);
s32 SD_PitchFromNote(s32 which, s32 a, s32 b, s32 depth);
#endif
