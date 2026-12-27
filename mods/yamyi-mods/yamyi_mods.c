/* Yamyi's optional interface mods, sharing one settings entry. */
#include "yamyi_mods.h"

static MemoriesMod colors, confirm;
static struct {
    YamyiColors colors;
    YamyiPrompt prompt;
} saved;
#define SAVED_VERSION 2
_Static_assert(sizeof(saved) == TRACKED_BOXES * 8 + 4 + 32, "the saved state has padding");

static void frame(void) { colors.frame(); confirm.frame(); }
static void applied(int on) { colors.applied(on); confirm.applied(on); }
int MemoriesModInit(const MemoriesModHost *host, MemoriesMod *mod)
{
    if (!YamyiColors_Init(host, &colors, &saved.colors) || !YamyiConfirm_Init(host, &confirm, &saved.prompt) ||
        !host->register_state(host, &saved, sizeof saved, SAVED_VERSION)) return 0;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->applied = applied;
    mod->reset = colors.reset; /* the question goes on by what the state kept */
    mod->overlay = colors.overlay;
    mod->overlay_signature = colors.overlay_signature;
    return 1;
}
