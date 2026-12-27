#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const MemoriesModHost *host;

static int sound = -1, n;
static void frame(void) { static s16 wave[64]; int i; n++; if (n == 5) { for (i = 0; i < 64; i++) wave[i] = i * 3000; sound = host->sound_add(host, wave, 32, 2, 22050); } if (host->pad(host, 0) & 0x4000) { if (!host->sound_play(host, sound, 300, -200)) host->log(host, "no sound"); } }
int MemoriesModInit(const MemoriesModHost *h, MemoriesMod *mod) { host = h; mod->api = 12; mod->frame = frame; return 1; }
