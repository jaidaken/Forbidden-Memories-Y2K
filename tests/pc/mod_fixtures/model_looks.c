/* A code mod for tools/pc/test_gpu_models.py: models drawn through the model
 * service (src/pc/models/model_service.h) with every look it offers, which 3D
 * Monsters does not use: tints, the four blends, fades, a flattened one, the
 * same model twice in a frame, and behind the field's cards or over the screen.
 * Among them a model with texture windows and three with polygons that blend by
 * themselves.
 *
 * With its setting "attack" at a card, the attack of that card's model instead,
 * its effects around it, at another model across the field; then the next
 * card's, "attacks" of them, over and over. */
#include "types.h"
#include "pc/models/model_service.h"
#include "pc/mods/modapi.h"

static const int cards[] = {1, 76, 106, 149, 484}; /* 76: windows; the last three: polygons that blend */
#define CARDS ((int)(sizeof(cards) / sizeof(cards[0])))
static const struct { unsigned tint; int blend, fade, height; } looks[] = {
    {0x808080, MODEL_BLEND_NONE, 0, MODEL_ONE},          {0xFF4020, MODEL_BLEND_NONE, 0, MODEL_ONE},
    {0x808080, MODEL_BLEND_HALF, 0, MODEL_ONE},          {0x60FF60, MODEL_BLEND_ADD, 0, MODEL_ONE},
    {0x404040, MODEL_BLEND_SUBTRACT, 0, MODEL_ONE},      {0xFFFFFF, MODEL_BLEND_ADD_QUARTER, 0, MODEL_ONE},
    {0x808080, MODEL_BLEND_NONE, 100, MODEL_ONE},        {0x8080FF, MODEL_BLEND_HALF, 170, MODEL_ONE},
    {0x808080, MODEL_BLEND_SUBTRACT, 60, MODEL_ONE / 2}, {0x808080, MODEL_BLEND_NONE, 250, MODEL_ONE},
};
#define LOOKS ((int)(sizeof(looks) / sizeof(looks[0])))

static const MemoriesModHost *host;
static int self, models[CARDS], frames;
static int attacker, target, which;

static void attack(int first)
{
    ModelPose pose;
    ModelEffect effect;
    if (!target) target = ModelService_Load(self, 1, 1);
    if (!attacker) {
        const int many = host->setting(host, "attacks", 1);
        attacker = ModelService_Load(self, first + which, 0);
        which = (which + 1) % (many < 1 ? 1 : many);
        frames = 0;
        if (!attacker) return; /* no such model */
        ModelService_Effect(self, attacker, target, 0, 300);
        ModelService_Play(self, attacker, MODEL_ROW_ATTACK, 100, 1);
    }
    if (!ModelService_Begin(self, MODEL_VIEW_FIELD, 1)) return;
    ModelService_Pose(&pose);
    pose.scale = 900;
    pose.z = 500;
    pose.yaw = MODEL_ONE / 2;
    ModelService_Draw(self, target, &pose, 0);
    pose.z = -300;
    pose.yaw = 0;
    ModelService_Draw(self, attacker, &pose, 0);
    ModelService_End(self);
    if (++frames > 60 && (!ModelService_EffectState(self, attacker, &effect) || effect.done || frames > 400)) {
        ModelService_EffectEnd(self);
        ModelService_Free(self, attacker);
        attacker = 0;
    }
}

static void frame(void)
{
    int i, loaded = 0;
    if (!ModelService_Begin(self, MODEL_VIEW_FIELD, 1)) return; /* no field yet */
    ModelService_End(self);
    if (host->setting(host, "attack", 0)) {
        attack(host->setting(host, "attack", 0));
        return;
    }
    for (i = 0; i < CARDS; i++) {
        if (!models[i]) models[i] = ModelService_Load(self, cards[i], i & 1);
        loaded += models[i] != 0;
    }
    if (loaded != CARDS || !ModelService_Begin(self, MODEL_VIEW_SCREEN, 1)) return;
    for (i = 0; i < 2 * CARDS; i++) {
        const int look = (i + frames / 12) % LOOKS;
        ModelPose pose;
        ModelBounds drawn;
        ModelService_Pose(&pose);
        pose.view = i < CARDS ? MODEL_VIEW_SCREEN : MODEL_VIEW_FIELD;
        pose.x = i < CARDS ? (i - 2) * 240 : (i - CARDS - 2) * 160;
        pose.y = i < CARDS ? 200 : 0;
        pose.yaw = frames * 24 + i * 300;
        pose.scale = i < CARDS ? 1600 : 700;
        pose.height = looks[look].height;
        pose.tint = looks[look].tint;
        pose.blend = looks[look].blend;
        pose.fade = looks[look].fade;
        pose.table = i & 1 ? MODEL_TABLE_FACE : MODEL_TABLE_SCENE;
        if (i >= CARDS) ModelService_Settle(self, models[i % CARDS]);
        ModelService_Draw(self, models[i % CARDS], &pose, &drawn);
    }
    ModelService_End(self);
    frames++;
}

static void reset(void)
{
    int i;
    for (i = 0; i < CARDS; i++) models[i] = 0;
    frames = attacker = target = which = 0;
}

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    self = ModelService_Owner(from->id);
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->reset = reset;
    return 1;
}
