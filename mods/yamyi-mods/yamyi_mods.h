/* The two parts of Yamyi Mods, and what a save state keeps of each: a mod
 * has one buffer (register_state), so both parts keep theirs in it, and work
 * in it all the time. After a load it is as the game that saved it had it,
 * before `reset` is called. Fixed sizes, no pointers and no padding: a
 * state's bytes are the file's. */
#ifndef YAMYI_MODS_H
#define YAMYI_MODS_H
#include "types.h"
#include "pc/mods/modapi.h"

#define TRACKED_BOXES 16

typedef struct {
    u32 guest_offset; /* Save-safe offset in the fixed two-MiB guest RAM. */
    u8 saved_color;
    u8 override_color;
    u8 active;
    u8 pad;
} SavedNameColor;

typedef struct {
    SavedNameColor names[TRACKED_BOXES]; /* the boxes whose name has our colour now */
    u32 painted;      /* the ramps in video memory that are ours, a bit a slot */
} YamyiColors;

typedef struct {
    s32 open;         /* the question is up: */
    s32 framed;       /* with the password screen's art, else on flat quads */
    s32 choice;       /* SEL_YES or SEL_NO */
    s32 wait_release; /* see menu_back_confirm.c for the rest */
    s32 saw_update;
    s32 ui_recent;
    s32 pad_taken;
    u16 pad_pressed, pad_repeat;
} YamyiPrompt;

int YamyiColors_Init(const MemoriesModHost *host, MemoriesMod *mod, YamyiColors *kept);
int YamyiConfirm_Init(const MemoriesModHost *host, MemoriesMod *mod, YamyiPrompt *kept);

#endif
