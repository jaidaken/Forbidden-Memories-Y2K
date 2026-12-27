#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "pc/cards/legacy_summon.h"

/* Exercise the actual controller adapter with a non-contiguous field grid. */
enum { HAND_SIZE = 5, DUEL_FIELD_SIDE_GRID_SLOT_COUNT = 20, DUEL_FIELD_ROW_SIZE = 5,
       DUEL_CARD_FLAG_OCCUPIED = 1, CARD_TYPE_MAGIC = 20, SD_SE_CHANGE, SD_SE_CANCEL };
typedef struct {
    struct { struct { int flags; } f; } status;
    int card_id, attack, stat_modifier;
} DuelCardRecord;
static DuelCardRecord gDuel_aCardRecords[30];
static struct { int flat[40]; } gDuel_abFieldGridCardRecordIndices;
static struct { int hand[5]; } state, *gDuel_pActiveSideState = &state;
static union { unsigned char bytes[12]; struct { char pad[8]; char face_down; } fields; } gAi_Selection;
static int gDuel_abHandCardRecordIndices[] = {0,1,2,3,4,15,16,17,18,19};
static int gDuel_bActiveSide, gDuel_wDisplayTransitionFlags, gDuel_bSceneSubStep;
static int gDuel_abCardLevelAttr[] = {0,8,4,6,0};
#define CARD_KIND(id) ((id) == 4 ? CARD_TYPE_MAGIC : 0)
static void SD_SEPlayFull(int sound) { (void)sound; }
static void DuelCard_RemoveFromField(DuelCardRecord *c) { c->status.f.flags = 0; }
#include "pc/cards/legacy_hand.inc"

int main(void)
{
    int attack[] = {500,100,400,200,300};
    int level, i, side;
    unsigned mask, chosen;
    for (level = 1; level <= 12; ++level) {
        int cost = level <= 4 ? 0 : level <= 6 ? 1 : 2;
        for (mask = 0; mask < 32; ++mask) {
            int count = __builtin_popcount(mask);
            int possible = cost ? count >= cost : count < 5;
            int dest = Legacy_Plan(level, mask, attack, &chosen);
            assert((dest >= 0) == possible);
            if (!possible) { assert(!chosen); continue; }
            assert(dest < 5 && !(chosen & ~mask));
            assert(__builtin_popcount(chosen) == cost);
            assert(!((mask & ~chosen) & (1u << dest)));
        }
    }
    assert(!Legacy_CanPlay(0, 31) && !Legacy_CanPlay(13, 31));
    for (side = 0; side < 2; ++side) {
        int base = side * 15;
        gDuel_bActiveSide = side;
        memset(gDuel_aCardRecords, 0, sizeof(gDuel_aCardRecords));
        for (i = 0; i < 5; ++i) {
            gDuel_abFieldGridCardRecordIndices.flat[side*20+10+i] = base+9-i;
            gDuel_abFieldGridCardRecordIndices.flat[side*20+15+i] = base+10+i;
            gDuel_aCardRecords[base+i].card_id = 1;
            Legacy_Field(2,i)->attack = attack[i];
        }
        gAi_Selection.bytes[0] = 11;
        assert(!Legacy_AiHand());
        Legacy_Pass();
        assert(gDuel_bSceneSubStep == 7 && gDuel_wDisplayTransitionFlags == 8);
        gDuel_aCardRecords[base+3].card_id = 2;
        assert(Legacy_AiHand() && gAi_Selection.bytes[0] == 14);
        for (i = 0; i < 5; ++i) Legacy_Field(2,i)->status.f.flags = 1;
        assert(!Legacy_Confirm(1, 2, 0));
        assert(!Legacy_Confirm(1, 2, 0) && Legacy_Row(2,0) == 31);
        Legacy_Cancel();
        assert(!Legacy_Confirm(1, 0, 0) && Legacy_Row(2,0) == 31);
        assert(Legacy_Confirm(1, 4, 0) && Legacy_Row(2,0) == 14);
        gAi_Selection.bytes[0] = 11;
        gAi_Selection.bytes[1] = 12;
        assert(Legacy_AiHand() && !gAi_Selection.bytes[1]);
        assert(gAi_Selection.bytes[6] == 4);
        assert(Legacy_Confirm(1, 3, 1) && Legacy_Row(2,0) == 4);
        assert(Legacy_Confirm(3, 2, 0) && !Legacy_Row(2,0));
        assert(!Legacy_Confirm(1, 0, 0));
    }
    puts("384 level/field combinations and both controller sides passed");
}
