#ifndef MEMORIES_PC_MODELS_MODEL_CHECK_H
#define MEMORIES_PC_MODELS_MODEL_CHECK_H
/* Whether the model data of a mod's file (notes/modding.md, "The record": its first stage) can be handed to the game. The game
 * believes every number in it: it follows offsets, indexes vertices and rows of animation, and writes into it as it draws. This
 * goes through all of that first, on a copy, as the game would, and says no to whatever would leave the data or write over what
 * is read as an offset later. All 621 records of the disc pass.
 *
 * What it does not see: pixels, palettes and samples, which can only look or sound wrong; the attack's code; and whether a
 * fight with it comes to its end, for which every part has to leave its row as the attack expects. */
#include <stddef.h>

/* `data`: `bytes` of model data, that will be parsed at the start of `room` bytes of memory, where its own work area has to fit
 * too. `pages`: the texture pages it brings besides a record's (0 to 8). 1, or 0 and in `why` what is wrong with it. */
int ModelCheck_Data(const unsigned char *data, size_t bytes, size_t room, int pages, char *why, size_t why_size);
/* The same with the record's other 180 sectors right after the data: its list of sounds and their bank too, which a battle
 * reads. As Mods_SetModelCheck wants it. */
int ModelCheck_Record(const unsigned char *data, size_t bytes, size_t room, int pages, char *why, size_t why_size);

#endif
