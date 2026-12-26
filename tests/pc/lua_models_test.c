/* src/pc/models/lua_models.c, the game's side of yfm.model, over stand-ins of the service, the cards and the disc: what a
 * name and a card come to. */
#include "pc/models/lua_models.c"
#include <assert.h>
#include <stdio.h>

ModelSlot gModel_aSlots[MODEL_SLOT_COUNT];
void (*G32 gMain_apFrameServiceCallbacks[4])(void);
static const MemoriesLuaModels *models;
static int art_of_its_own, sectors_read;
static uint8_t art_seen, art_patched;

void Duel_DrawFieldCards(void) {}
void MemoriesLuaModels_Set(const MemoriesLuaModels *given) { models = given; }
int Cards_Valid(int id) { return id >= 1 && id <= 800; }
int Cards_HasModel(int id) { return Cards_Valid(id) && id != 300; }
int Cards_ModelId(int id) { return id == 800 ? 0x8001 : id > 722 ? 5 : id; }
int Cards_BaseId(int id) { return id > 722 ? 5 : id; }
const unsigned char *Cards_FieldArtRecord(int id)
{
    static unsigned char own[ART_SECTORS * SECTOR] = {77};
    return id == art_of_its_own ? own : NULL;
}
void Cards_PatchArtRecord(int id, unsigned char *record) { record[1] = (unsigned char)id; }
int Memories_DiscFileStart(const char *path) { return strcmp(path, "\\DATA\\WA_MRG.MRG;1") ? -1 : 1000; }
int Memories_DiscReadSectors(int lba, int sectors, void *out)
{
    assert(sectors == 7);
    sectors_read = lba;
    memset(out, 55, 7 * SECTOR);
    return sectors;
}
int Mods_ModelCount(void) { return 3; }
int Mods_Model(int i, const char **name, const struct JsonValue **base, int *mod)
{
    static const char *const names[] = {"one", "two", "one"};
    (void)base, (void)mod;
    *name = names[i];
    return 0;
}
int rsin(int angle) { return angle + 1; }
int rcos(int angle) { return angle + 2; }

int ModelService_Picture(int owner, const uint8_t *texels, const uint16_t *colors, int w, int h)
{
    (void)owner;
    assert(w == 102 && h == 96 && (const uint8_t *)colors - texels == CARD_ART_CLUT);
    art_seen = texels[0], art_patched = texels[1];
    return 33;
}
#define UNUSED(name, ...) int name(__VA_ARGS__) { assert(!"not reached"); return 0; }
UNUSED(ModelService_Load, int a, int b, int c)
UNUSED(ModelService_Restore, int a, const ModelSaved *b)
UNUSED(ModelService_Begin, int a, int b, int c)
UNUSED(ModelService_Free, int a, int b)
UNUSED(ModelService_Effect, int a, int b, int c, int d, int e)
UNUSED(ModelService_EffectState, int a, int b, ModelEffect *c)
void ModelService_FreeOwner(int a) { (void)a; }
void ModelService_End(int a) { (void)a; }
void ModelService_EffectEnd(int a) { (void)a; }
UNUSED(ModelService_Save, int a, int b, ModelSaved *c)
UNUSED(ModelService_Play, int a, int b, int c, int d, int e)
UNUSED(ModelService_Seek, int a, int b, int c, int d)
UNUSED(ModelService_Speed, int a, int b, int c)
UNUSED(ModelService_RowFrames, int a, int b, int c)
UNUSED(ModelService_Animation, int a, int b, ModelAnimation *c)
UNUSED(ModelService_Sounds, int a, int b, ModelSound *c, int d)
UNUSED(ModelService_ReadRecord, int a, int b, int c, int d, void *e)
UNUSED(ModelService_Draw, int a, int b, const ModelPose *c, ModelBounds *d)
UNUSED(ModelService_Bounds, int a, int b, const ModelPose *c, ModelBounds *d)
UNUSED(ModelService_Settle, int a, int b)
UNUSED(ModelService_Body, int a, int b, int c, ModelBody *d)
UNUSED(ModelService_Parts, int a, int b, const ModelPose *c, ModelPlace *d, int e)
UNUSED(ModelService_Project, int a, int b, int c, int d, int e, int *f, int *g, int *h)
UNUSED(ModelService_DrawPicture, int a, int b, const ModelQuad *c)

int main(void)
{
    int w = 0, h = 0;
    MemoriesLuaModels_Install();
    assert(models);
    /* Whose model: a card's own, an added one's, a mod's by name (the later of two), none. */
    assert(models->find(9, NULL) == 9 && models->find(730, NULL) == 5 && models->find(800, NULL) == 0x8001 && !models->find(300, NULL) && !models->find(5000, NULL));
    assert(models->find(0, "two") == CARDS_MODEL_MOD_FIRST + 2 && models->find(0, "one") == CARDS_MODEL_MOD_FIRST + 3 && !models->find(0, "three"));
    assert(models->of_file(MODS_MODEL_FILE_FIRST) == CARDS_MODEL_FILE_FIRST + 1);
    /* A card's art: the disc's record of its base with the mod's over it, or the one it has for the field. */
    assert(models->card_picture(1, 9, &w, &h) == 33 && w == 102 && h == 96 && art_seen == 55 && art_patched == 9 && sectors_read == 1000 + 8 * 7 + 722);
    assert(models->card_picture(1, 730, &w, &h) == 33 && sectors_read == 1000 + 4 * 7 + 722 && !models->card_picture(1, 5000, &w, &h));
    art_of_its_own = 9;
    assert(models->card_picture(1, 9, &w, &h) == 33 && art_seen == 77);
    /* The game's slot with a model of the service's in it, or with one of the game's. */
    assert(!models->lent());
    gModel_aSlots[0].entries = (struct _GsCOORDUNIT *)0x90000010u;
    assert(models->lent());
    gModel_aSlots[0].entries = (struct _GsCOORDUNIT *)(0x90000000u + 24 * 0x40000u);
    assert(!models->lent());
    /* The field: its drawing, and its slot. */
    assert(!models->field());
    gMain_apFrameServiceCallbacks[3] = Duel_DrawFieldCards;
    assert(!models->field());
    gModel_aSlots[2].is_active = 1;
    assert(models->field());
    assert(models->sine(10) == 11 && models->cosine(10) == 12);
    puts("lua_models_test: ok");
    return 0;
}
