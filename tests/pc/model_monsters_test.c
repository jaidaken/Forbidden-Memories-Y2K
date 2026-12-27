/* mods/3d-monsters/field_models.c over a stand-in of the model service: where
 * its models and the duel's camera go back to when a save state is loaded,
 * what turning it off leaves, and a direct attack, which has one big card.
 *
 * The mod is included whole. What these do not reach is left out of the link
 * (CMakeLists.txt), so a call of it ends the test. */
#include "../../mods/3d-monsters/field_models.c"

static int failures;
#define EXPECT(condition)                                                         \
    do {                                                                          \
        if (!(condition)) {                                                       \
            fprintf(stderr, "model_monsters_test:%d: %s\n", __LINE__, #condition); \
            failures++;                                                           \
        }                                                                         \
    } while (0)

/* The service: which places are held, and what was asked. */
static int held[CACHE + 2], freed_all, draws, asked[32], asks, opened = -1, elsewhere;
static int place(int wanted)
{
    int i;
    for (i = 1; i <= CACHE + 1; i++) {
        if (!held[i] && (!wanted || wanted == i)) {
            held[i] = 1;
            return i;
        }
    }
    return 0;
}
int ModelService_Owner(const char *id) { (void)id; return 0; }
int ModelService_Load(int owner, int model, int stance) { (void)owner; (void)model; (void)stance; return place(0); }
int ModelService_Free(int owner, int handle) { (void)owner; if (handle > 0 && handle <= CACHE + 1) held[handle] = 0; return 1; }
void ModelService_FreeOwner(int owner) { (void)owner; memset(held, 0, sizeof(held)); freed_all++; }
void ModelService_Forget(int owner) { ModelService_FreeOwner(owner); }
static ModelSaved kept_by_service[CACHE + 2], back[CACHE + 2]; /* by place: what a state has of it, and what it was given back */
int ModelService_Save(int owner, int handle, ModelSaved *out) { (void)owner; memset(out, 0, sizeof(*out)); *out = kept_by_service[handle]; return handle != 0; }
int ModelService_Restore(int owner, const ModelSaved *from)
{
    int at = place(from->handle);
    (void)owner;
    asked[asks++ & 31] = from->handle;
    if (at) back[at] = *from;
    return at;
}
void ModelService_Pose(ModelPose *pose) { memset(pose, 0, sizeof(*pose)); }
int ModelService_Bounds(int owner, int handle, const ModelPose *pose, ModelBounds *out)
{
    (void)owner; (void)handle;
    elsewhere += pose->view != opened;
    memset(out, 0, sizeof(*out));
    out->right = out->bottom = 100;
    return 1;
}
int ModelService_Body(int owner, int handle, int yaw, ModelBody *out) { (void)owner; (void)handle; (void)yaw; memset(out, 0, sizeof(*out)); return 1; }
int ModelService_Animation(int owner, int handle, ModelAnimation *out) { (void)owner; (void)handle; memset(out, 0, sizeof(*out)); return 1; }
int ModelService_Begin(int owner, int view, int restore) { (void)owner; (void)restore; opened = view; return 1; }
void ModelService_End(int owner) { (void)owner; }
int ModelService_Draw(int owner, int handle, const ModelPose *pose, ModelBounds *drawn)
{
    (void)owner; (void)handle; (void)drawn;
    EXPECT(pose->table == 1 && pose->leave_out);
    draws++;
    return 1;
}
void ModelService_EffectEnd(int owner) { (void)owner; }

void FieldArt_Init(const MemoriesModHost *from, int owner) { (void)from; (void)owner; }
void FieldArt_DrawFrame(void) {}
static int art_reset;
void FieldArt_Reset(void) { art_reset++; }
unsigned FieldArt_Frame(void) { return 0; }
void FieldArt_SetFrame(unsigned value) { (void)value; }
void FightSounds_Release(void) {}
void FightSounds_Update(int side, const ModelAnimation *now, int playing) { (void)side; (void)now; (void)playing; }

DisplayObjectWorkSlots gDisplayObject_apWorkSlots;
ViewState gViewState_Current;
static int orbits;
void ViewState_ApplyOrbit(void) { orbits++; }
u8 gDuel_bSceneSubStep = 3, gDuel_bAnimatedBattleRequested;
s8 gDuel_bPresentationCursor;
GsOT *G32 gGraphics_apOrderingTables[4];

static int quiet(const MemoriesModHost *from) { (void)from; return 0; }
static int knob(const MemoriesModHost *from, const char *key, int fallback)
{
    (void)from;
    return !strcmp(key, "battle") || !strcmp(key, "battle_test") ? 1 : fallback;
}
u16 gDuel_wSceneStateFlags = DUEL_SCENE_BATTLE;
__typeof__(gCardPreview_Resources[0]) gCardPreview_Resources[2];

static void stand(int entry, int card, int tag)
{
    cache[entry].card = card;
    cache[entry].tag = tag;
    cache[entry].scale = 1000;
    cache[entry].model = place(entry + 1);
    kept_by_service[entry + 1] = (ModelSaved){entry + 1, card, 0, 1, 100 + entry, 8, 1, 92 + entry, 5000};
}

int main(void)
{
    static MemoriesModHost stand_in;
    static GsOT face;
    static DisplayObject card;

    stand_in.log_enabled = quiet;
    stand_in.setting = knob;
    host = &stand_in;
    self = 0;

    /* A fighter between two monsters is not saved: the second goes back to
     * the entry, and the place in the service, its polygons name. */
    stand(0, 11, 0);
    stand(1, 12, FIELD_TAG);
    stand(2, 13, 0);
    keep();
    reset();
    restore();
    EXPECT(cache[0].card == 11 && cache[0].model == 1 && !cache[1].card && cache[2].card == 13 && cache[2].model == 3);
    /* Each goes on in its rest where it was. */
    EXPECT(back[1].row == 1 && back[1].position == 100 && back[1].speed == 8 && back[1].shown == 92 && back[3].position == 102 &&
           back[3].packets == 5000);
    /* A mod holds the first's: another place, after its own was asked for. */
    reset();
    held[1] = 1;
    asks = 0;
    restore();
    EXPECT(asked[0] == 1 && asked[1] == 3 && asked[2] == 0 && cache[0].card == 11 && cache[0].model == 2 && cache[2].model == 3);
    /* Its first free place is the second's own: that one has it. And the
     * number asked for is the one it had, not its entry's. */
    reset();
    saved.monsters[2].model.handle = 2;
    held[1] = 1;
    restore();
    EXPECT(cache[2].card == 13 && cache[2].model == 2 && cache[0].card == 11 && cache[0].model == 3);

    /* In the middle of a fight on the field: the camera is the fight's, moved in, and the load puts back the duel's, once.
     * The fight begins again and finds that one; and one more state made then has it, too. */
    gViewState_Current.distance = 1000, gViewState_Current.angle = -300;
    gViewState_Current.view.vrx = 1, gViewState_Current.view.vry = -2, gViewState_Current.view.vrz = 3;
    fight_view = gViewState_Current;
    attack.stage = STAGE_FIELD, attack.phase = ATTACK_FIRST, attack.frames = 90, attack.holding = 1;
    attack.at[0] = 50, attack.home[1][1] = 200, attack.turn = 400;
    fight_camera();
    EXPECT(fight_moved && gViewState_Current.distance == 600 && gViewState_Current.angle != -300 && gViewState_Current.view.vry == -50);
    keep();
    reset();
    memset(&fight_view, 0, sizeof(fight_view)); /* as in a new process */
    orbits = 0;
    EXPECT(!fight_moved && attack.phase == ATTACK_IDLE && gViewState_Current.distance == 600); /* as the state has it */
    restore();
    EXPECT(!fight_moved && orbits == 1 && gViewState_Current.distance == 1000 && gViewState_Current.angle == -300 &&
           gViewState_Current.view.vrx == 1 && gViewState_Current.view.vry == -2 && gViewState_Current.view.vrz == 3);
    /* With no fight on, the camera is the state's own. */
    keep();
    reset();
    gViewState_Current.distance = 800;
    orbits = 0;
    restore();
    EXPECT(!orbits && gViewState_Current.distance == 800);

    /* Turned off it holds nothing, and knows it. */
    freed_all = art_reset = 0;
    applied(0);
    EXPECT(freed_all == 1 && art_reset == 1 && !cache[0].card && !cache[0].model && !cache[2].card && !cache[2].model);

    /* A direct attack: one big card, and no other to read. */
    gGraphics_apOrderingTables[1] = &face;
    card.flags = DISPLAY_OBJECT_RENDERABLE_MASK & ~4u;
    card.ot_index = 1;
    gDisplayObject_apWorkSlots.slots[0] = &card;
    gDisplayObject_apWorkSlots.slots[2] = &card;
    EXPECT(draw_battle() == 1 && draws == 1);
    EXPECT(opened == MODEL_VIEW_SCREEN && !elsewhere); /* first seen there, it is measured through that camera */

    if (failures) {
        return 1;
    }
    puts("model_monsters_test: ok");
    return 0;
}
