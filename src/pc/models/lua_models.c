/* The game's side of yfm.model (src/pc/mods/lua_model.h): the model service, and what a script asks of the cards. */
#include "pc/mods/lua_model.h"
#include "types.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "psyq/libgs.h"
#include "ygo_types.h"
#include "game/duel_scene.h"
#include "game/main.h"
#include "game/main_services.h"
#include "game/model.h"
#include "pc/cards/art.h"
#include "pc/cards/cards.h"
#include "pc/mods/mods.h"
#include "pc/sdk/disc.h"
#include <string.h>

#define SECTOR 2048
#define ART_SECTORS 7

/* A name: a later mod's wins, as for a card's "model". */
static int find(int card, const char *name)
{
    int model = 0;
    if (!name) return Cards_HasModel(card) ? Cards_ModelId(card) : 0;
    for (int i = 0; i < Mods_ModelCount(); i++) {
        const char *its = NULL;
        if (!Mods_Model(i, &its, NULL, NULL) && its && !strcmp(its, name)) model = CARDS_MODEL_MOD_FIRST + i + 1; /* one more, as Cards_ModelId */
    }
    return model;
}

static int of_file(int place) { return CARDS_MODEL_MOD_FIRST + place + 1; }

/* As 3D Monsters' "Card art" has it (mods/3d-monsters/field_art.c). */
static int card_picture(int owner, int card, int *w, int *h)
{
    static u8 record[ART_SECTORS * SECTOR];
    static int first = -2;
    const unsigned char *art;
    if (!Cards_Valid(card)) return 0;
    if (!(art = Cards_FieldArtRecord(card))) {
        if (first == -2) first = Memories_DiscFileStart("\\DATA\\WA_MRG.MRG;1");
        if (first < 0 || Memories_DiscReadSectors(first + (Cards_BaseId(card) - 1) * ART_SECTORS + CARD_COUNT, ART_SECTORS, record) != ART_SECTORS)
            return 0;
        Cards_PatchArtRecord(card, record);
        art = record;
    }
    *w = CARD_ART_WIDTH;
    *h = CARD_ART_HEIGHT;
    return ModelService_Picture(owner, art + CARD_ART_PIXELS, (const uint16_t *)(const void *)(art + CARD_ART_CLUT), CARD_ART_WIDTH, CARD_ART_HEIGHT);
}

/* The slot's model lies where the service keeps its own (model_service.c, ARENA_BASE). */
static int lent(void)
{
    return (u32)(uintptr_t)gModel_aSlots[0].entries - 0x90000000u < MODEL_SERVICE_MODELS * 0x40000u;
}

static int field(void) { return gMain_apFrameServiceCallbacks[3] == Duel_DrawFieldCards && gModel_aSlots[2].is_active != 0; }

static int sine(int angle) { return rsin(angle); }
static int cosine(int angle) { return rcos(angle); }

void MemoriesLuaModels_Install(void)
{
    static const MemoriesLuaModels models = {
        find, of_file, ModelService_Load, ModelService_Picture, card_picture, ModelService_Free, ModelService_FreeOwner,
        ModelService_Save, ModelService_Restore, ModelService_Play, ModelService_Seek, ModelService_Speed, ModelService_RowFrames,
        ModelService_Animation, ModelService_Sounds, ModelService_ReadRecord, ModelService_Begin, ModelService_End,
        ModelService_Draw, ModelService_Bounds, ModelService_Settle, ModelService_Body, ModelService_Parts, ModelService_Project,
        ModelService_DrawPicture, ModelService_Effect, ModelService_EffectState, ModelService_EffectEnd, lent, field, sine, cosine};
    MemoriesLuaModels_Set(&models);
}
