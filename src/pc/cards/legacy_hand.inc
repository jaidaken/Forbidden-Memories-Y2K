/* Included by duel_scene.c so both controllers use its active-side mappings. */
#include "legacy_summon.h"

static unsigned legacy_tributes;

static void Legacy_Cancel(void)
{
    legacy_tributes = 0;
}

static DuelCardRecord *Legacy_Field(int row, int col)
{
    int offset = gDuel_bActiveSide * DUEL_FIELD_SIDE_GRID_SLOT_COUNT;
    return &gDuel_aCardRecords[gDuel_abFieldGridCardRecordIndices.flat[
        offset + row * DUEL_FIELD_ROW_SIZE + col]];
}

static unsigned Legacy_Row(int row, int *attack)
{
    unsigned mask = 0;
    int i;
    for (i = 0; i < 5; ++i) {
        DuelCardRecord *card = Legacy_Field(row, i);
        int occupied = !!(card->status.f.flags & DUEL_CARD_FLAG_OCCUPIED);
        if (occupied) mask |= 1u << i;
        if (attack) attack[i] = occupied ? card->attack + card->stat_modifier : 0;
    }
    return mask;
}

static int Legacy_Level(int id)
{
    return gDuel_abCardLevelAttr[id] & 15;
}

/* Normalize script and guard results before the original handler can swap
 * deck cards into the hand. Try the requested card, then the other slots. */
static int Legacy_AiHand(void)
{
    int attack[5], i, slot, id, col, monster;
    unsigned occupied = Legacy_Row(2, attack), back = Legacy_Row(3, 0);
    int preferred = gAi_Selection.bytes[0] - 11;
    for (i = -1; i < HAND_SIZE; ++i) {
        slot = i < 0 ? preferred : i;
        if (slot < 0 || slot >= HAND_SIZE || gDuel_pActiveSideState->hand[slot] < 0) continue;
        id = gDuel_aCardRecords[gDuel_abHandCardRecordIndices[
            gDuel_bActiveSide * HAND_SIZE + slot]].card_id;
        if (id <= 0) continue;
        monster = CARD_KIND(id) < CARD_TYPE_MAGIC;
        if (monster) {
            col = Legacy_Plan(Legacy_Level(id), occupied, attack, &legacy_tributes);
            if (col < 0) continue;
        } else {
            for (col = 0; col < 5 && (back & (1u << col)); ++col) {}
            if (col == 5) continue;
        }
        gAi_Selection.bytes[0] = slot + 11;
        gAi_Selection.bytes[1] = 0;
        gAi_Selection.bytes[6] = col + (monster ? 1 : 6);
        if (!monster) {
            /* Preserve an ordinary scripted Spell activation. Equips need
             * a target, so fallback plays put them in the back row. */
            if (i >= 0 || CARD_KIND(id) != CARD_TYPE_MAGIC)
                gAi_Selection.fields.face_down = 1;
        }
        else if (i >= 0) gAi_Selection.fields.face_down = 0;
        return 1;
    }
    return 0;
}

static void Legacy_Pass(void)
{
    Legacy_Cancel();
    gDuel_wDisplayTransitionFlags = 8;
    gDuel_bSceneSubStep = 7;
}

static int Legacy_Confirm(int id, int col, int cpu)
{
    int level = Legacy_Level(id), i, result, attack[5];
    unsigned occupied = Legacy_Row(2, attack);
    if (cpu) {
        if (Legacy_Plan(level, occupied, attack, &legacy_tributes) != col) return 0;
    } else {
        result = Legacy_Select(level, occupied, &legacy_tributes, col);
        if (result != LEGACY_READY) {
            SD_SEPlayFull(result == LEGACY_MORE ? SD_SE_CHANGE : SD_SE_CANCEL);
            return 0;
        }
    }
    for (i = 0; i < 5; ++i)
        if (legacy_tributes & (1u << i)) DuelCard_RemoveFromField(Legacy_Field(2, i));
    legacy_tributes = 0;
    return 1;
}
