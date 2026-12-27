/* A code mod for tools/pc/test_gpu_scenes.py: its own .glb file, wall.glb, drawn before the field's monsters through the model
 * service (src/pc/models/model_service.h), as the script beside it does through yfm.model. */
#include "types.h"
#include "pc/models/model_service.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>

static const MemoriesModHost *host;
static int self, scene, asked;

static void load(void)
{
    static char bytes[1 << 16];
    char why[256];
    FILE *file = host->open_asset(host, "wall.glb");
    size_t size = file ? fread(bytes, 1, sizeof(bytes), file) : 0;
    if (file) fclose(file);
    asked = 1;
    if (!(scene = ModelService_LoadScene(self, bytes, (uint32_t)size, why, sizeof(why)))) host->log(host, "script error: %s", why);
}

static void frame(void)
{
    ScenePose pose;
    if (!asked) load();
    if (!scene) return;
    ModelService_ScenePose(&pose);
    pose.z = -190;
    ModelService_DrawScene(self, scene, &pose);
}

static void stop(void) { ModelService_FreeOwner(self); }

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    self = ModelService_Owner(from->id);
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->shutdown = stop;
    return 1;
}
