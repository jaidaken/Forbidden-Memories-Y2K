/* The whole of Yamyi Mods over stand-ins of the game: what a save state gives
 * back of it. A state is the mod's registered buffer, the video memory where
 * the text's colours are, and the text box. One made with a coloured name on
 * the screen shows it still, and one made with "RETURN TO TITLE?" open has the
 * question, which can be answered.
 *
 * The mod's three files are linked in as they are and reached through what
 * they ask of the host. Text boxes lie in the console's RAM, so the program is
 * a 32-bit one (CMakeLists.txt). */
#include "types.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "psyq/libgs.h"
#include "game/duel_effect_states.h"
#include "game/duel_effect_text.h"
#include "game/input.h"
#include "game/library_graphics.h"
#include "game/ordering_tables.h"
#include "overlays/main_menu/frontend.h"
#include "pc/compat/mman.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int failures;
#define EXPECT(condition)                                                     \
    do {                                                                      \
        if (!(condition)) {                                                   \
            fprintf(stderr, "yamyi_load_test:%d: %s\n", __LINE__, #condition); \
            failures++;                                                       \
        }                                                                     \
    } while (0)

int MemoriesModInit(const MemoriesModHost *host, MemoriesMod *mod);

/* --- the game --------------------------------------------------------------- */

#define RAMP(slot) (vram + (232 + (slot)) * 1024 + 640)
static u16 vram[1024 * 512];
int LoadImage(RECT *r, u32 *pixels)
{
    int row;
    for (row = 0; row < r->h; row++)
        memcpy(vram + (r->y + row) * 1024 + r->x, (u16 *)pixels + row * r->w, (size_t)r->w * 2);
    return 0;
}
int DrawSync(int mode) { (void)mode; return 0; }

int gCard_nCount = 2;
s16 gDuel_wSelectedCardID = 1;
u8 gMain_bActiveModeState;
LibraryState gLibrary_State;
const char *const Tables_DuelistNames[40] = {"", "Opponent"};
int Cards_Valid(int id) { return id > 0 && id <= gCard_nCount; }
int Cards_Named(const char *name) { (void)name; return 0; }
int Cards_BaseId(int id) { return id; }
const unsigned char *Cards_NameText(int id) { static const u8 name[] = {1, 0xFF}; (void)id; return name; }
const unsigned char *Text_Resolve(int id, const unsigned char *retail) { (void)id; return retail; }
unsigned Glyphs_Character(int code) { (void)code; return 'A'; }
const unsigned short *Tables_PoolFor(int duelist, int pool, const unsigned short *retail)
{ (void)duelist; (void)pool; (void)retail; return NULL; }
s32 Library_GetGridCursorCardId(u8 *state) { (void)state; return 0; }
unsigned int Library_GetCardFlags(unsigned char *base, int index) { (void)base; (void)index; return 0; }
int Menu_Height(void) { return 0; }

void Text_ExpandSelectedCardInfo(DuelEffectChannel *box) { (void)box; }
DuelEffectChannel *DuelEffect_InitEntry(s32 index, s32 value, s32 flags)
{ (void)index; (void)value; (void)flags; return NULL; }
void TextBox_Destroy(DuelEffectChannel *box) { (void)box; }
void Library_UpdateScreen(void) {}

u8 gMain_bMenuID = 5, gMainMenu_bBackRequested;
volatile u16 gInput_awPadPressed[INPUT_PAD_COUNT], gInput_awPadHeld[INPUT_PAD_COUNT], gInput_awPadRepeat[INPUT_PAD_COUNT];
u32 gInput_dwDeferredPressed, gInput_dwDeferredRepeat;
GsOT *G32 gGraphics_apOrderingTables[4];
static int sorted, framed, left, wheel_saw;
void GsSortPoly(void *primitive, GsOT *table, unsigned short depth)
{
    (void)table; (void)depth;
    sorted++;
    framed += ((const u8 *)primitive)[7] == 0x2C && ((const u16 *)primitive)[11] == 13; /* a piece of the frame's page */
}
void SD_SEPlay(s32 id, s32 volume, s32 pan) { (void)id; (void)volume; (void)pan; }
int SaveMenu_Active(void) { return 0; }
int Menu_IsOpen(void) { return 0; }
int DeckMenu_Active(void) { return 0; }
static u16 buttons;
void Input_UpdatePads(void) { gInput_awPadPressed[0] = gInput_awPadHeld[0] = gInput_awPadRepeat[0] = buttons; }
s32 MainMenu_UpdateFrontendMenu(void) { wheel_saw |= gInput_awPadPressed[0]; return 0; }
void MainMenu_StartFrontendEntryTransition(s32 mode) { left += mode == 1 && gMainMenu_bBackRequested; }

/* --- the host --------------------------------------------------------------- */

static struct { void *function, *replacement; } hooks[16];
static int hook_count;
static int host_hook(const MemoriesModHost *host, void *function, void *replacement, void **original)
{
    (void)host;
    hooks[hook_count].function = function;
    hooks[hook_count++].replacement = replacement;
    *original = function;
    return hook_count;
}
static void *hooked(void *function)
{
    int i;
    for (i = 0; i < hook_count; i++) if (hooks[i].function == function) return hooks[i].replacement;
    abort();
}
#define CALL(function) ((__typeof__(&function))hooked((void *)function))

static unsigned char *buffer, state_buffer[1024];
static size_t buffer_size;
static int host_register_state(const MemoriesModHost *host, void *data, size_t size, unsigned version)
{
    (void)host; (void)version;
    buffer = data;
    buffer_size = size;
    return size <= sizeof(state_buffer);
}
static int colored = 1, confirming = 1;
static int host_setting(const MemoriesModHost *host, const char *key, int fallback)
{
    (void)host;
    return !strcmp(key, "rarity_name_colors") ? colored : !strcmp(key, "confirm_exit") ? confirming : fallback;
}
static void host_log(const MemoriesModHost *host, const char *format, ...) { (void)host; (void)format; }
static int host_log_enabled(const MemoriesModHost *host) { (void)host; return 0; }
static int host_disc_file_start(const MemoriesModHost *host, const char *path) { (void)host; (void)path; return 0; }
/* The ramps' sector: white, a grey in the others, and an empty last one. */
static int host_disc_read(const MemoriesModHost *host, int lba, int sectors, void *out)
{
    u16 *words = out;
    int i;
    (void)host;
    memset(out, 0, (size_t)sectors * 2048);
    if (lba != 5826) return sectors;
    for (i = 0; i < 7 * 16; i++) words[i] = (u16)(i % 16 * 2 * 0x421);
    return sectors;
}
static const char *ini = "[Colors]\nmagenta = 7 (255,0,255)\n[cards]\n1 = magenta\n";
static FILE *host_open_data(const MemoriesModHost *host, const char *path, const char *mode)
{
    FILE *file = tmpfile();
    (void)host; (void)path;
    if (file && *mode == 'r') {
        fputs(ini, file);
        rewind(file);
    }
    return file;
}

static MemoriesMod mod;
static DuelEffectChannel *box;

/* --- a state ---------------------------------------------------------------- */

static u16 state_ramps[8][16];
static DuelEffectChannel state_box;
static void save(void)
{
    int i;
    memcpy(state_buffer, buffer, buffer_size);
    for (i = 0; i < 8; i++) memcpy(state_ramps[i], RAMP(i), sizeof(state_ramps[i]));
    state_box = *box;
}
static void load(void)
{
    int i;
    memcpy(buffer, state_buffer, buffer_size);
    for (i = 0; i < 8; i++) memcpy(RAMP(i), state_ramps[i], sizeof(state_ramps[i]));
    *box = state_box;
    if (mod.reset) mod.reset();
}

static void text_command(u8 command)
{
    static u8 stream[2];
    stream[0] = command;
    box->streams[0] = stream;
    box->stream_index = 0;
    CALL(Text_ExpandSelectedCardInfo)(box);
}
static int empty(const u16 *ramp)
{
    int i;
    for (i = 0; i < 16; i++) if (ramp[i]) return 0;
    return 1;
}

static const u8 NAME = 0x20, DESCRIPTION = 0x40;
/* In the buffer (yamyi_mods.h): the first box's colour of ours, the ramps that are ours, and the question's count of frames. */
enum { OVERRIDE_AT = 5, PAINTED_AT = 16 * 8, RECENT_AT = PAINTED_AT + 4 + 5 * 4 };
static unsigned char *kept_names(void) { return buffer; }

static void names(void)
{
    u16 drawn[16], other[16];

    box->color_index = 2;
    EXPECT(empty(RAMP(7)));
    text_command(NAME);
    EXPECT(box->color_index == 7 && RAMP(7)[15] == 0x781E && RAMP(7)[0] == 0);
    memcpy(drawn, RAMP(7), sizeof(drawn));
    mod.frame();
    save();

    /* The name is on the screen in that ramp, and stays in it. */
    text_command(DESCRIPTION);
    EXPECT(box->color_index == 2);
    load();
    EXPECT(!memcmp(RAMP(7), drawn, sizeof(drawn)) && box->color_index == 7);
    mod.frame();
    EXPECT(!memcmp(RAMP(7), drawn, sizeof(drawn)) && box->color_index == 7);
    text_command(DESCRIPTION); /* and the text after it has the game's colour */
    EXPECT(box->color_index == 2);

    /* So also where the colours were off since. */
    colored = 0;
    mod.frame();
    EXPECT(empty(RAMP(7)));
    colored = 1;
    load();
    EXPECT(!memcmp(RAMP(7), drawn, sizeof(drawn)) && box->color_index == 7);

    /* Off as it is loaded: the game's own again, with nothing of the mod's left. */
    colored = 0;
    load();
    EXPECT(empty(RAMP(7)) && box->color_index == 2);
    colored = 1;

    /* A state from before any name was coloured has no ramp of ours, and the next name brings it. */
    save();
    text_command(NAME);
    EXPECT(!empty(RAMP(7)));
    load();
    EXPECT(empty(RAMP(7)) && box->color_index == 2);
    text_command(NAME);
    EXPECT(!memcmp(RAMP(7), drawn, sizeof(drawn)));

    /* One made under another file, which had built the sixth ramp, too: that one is the disc's again. */
    save();
    memset(state_ramps[5], 0x11, sizeof(state_ramps[5]));
    memcpy(&state_buffer[PAINTED_AT], &(u32){1u << 7 | 1u << 5}, 4);
    load();
    EXPECT(RAMP(5)[15] == 30 * 0x421 && RAMP(5)[0] == 0 && !memcmp(RAMP(7), drawn, sizeof(drawn)));
    /* But not while a name is in it. */
    memset(other, 0x11, sizeof(other));
    state_buffer[OVERRIDE_AT] = state_box.color_index = 5;
    load();
    mod.frame();
    EXPECT(!memcmp(RAMP(5), other, sizeof(other)) && box->color_index == 5);
    text_command(DESCRIPTION);
    mod.frame();
    EXPECT(RAMP(5)[15] == 30 * 0x421 && box->color_index == 2);
    /* And the slot of both files is in the colour that ours has. */
    memset(state_ramps[7], 0x11, sizeof(state_ramps[7]));
    load();
    EXPECT(!memcmp(RAMP(7), drawn, sizeof(drawn)));
    text_command(DESCRIPTION);

    /* A box that is not in the console's RAM is nobody's. */
    colored = 0;
    memcpy(state_buffer, &(u32){0x200000u}, 4);
    load();
    memcpy(state_buffer, &(u32){0xF0000000u}, 4);
    load();
    colored = 1;
    memset(kept_names(), 0, 16 * 8);
}

/* One frame of the menu wheel, as the game goes through it: the question is up when something was drawn over the wheel. */
static int wheel(u16 pressed)
{
    const int up = buffer[PAINTED_AT + 4] != 0;
    buttons = pressed;
    sorted = framed = 0;
    CALL(Input_UpdatePads)();
    if (up) EXPECT(!gInput_awPadPressed[0] && !gInput_awPadRepeat[0]); /* its own before anything else reads them */
    CALL(MainMenu_UpdateFrontendMenu)();
    mod.frame();
    return sorted;
}
static void circle(void)
{
    gMainMenu_bBackRequested = 1;
    CALL(MainMenu_StartFrontendEntryTransition)(1);
}

static void question(void)
{
    int drawn;
    EXPECT(!wheel(0));
    circle();
    EXPECT(!left && !gMainMenu_bBackRequested);
    drawn = wheel(0);
    EXPECT(drawn && framed);
    EXPECT(wheel(0) == drawn);
    save();
    wheel(PAD_BUTTON_CANCEL);
    EXPECT(!wheel(0));

    /* It is up still, waits for its answer, and the wheel under it sees no buttons. */
    load();
    wheel_saw = 0;
    EXPECT(wheel(0) == drawn && framed);
    EXPECT(wheel(PAD_DIRECTION_LEFT) == drawn);
    save(); /* with the other answer chosen */
    wheel(PAD_BUTTON_CANCEL);
    load();
    EXPECT(!left);
    wheel(PAD_BUTTON_CROSS);
    EXPECT(left == 1 && gMainMenu_bBackRequested && !wheel_saw && !wheel(0));
    gMainMenu_bBackRequested = 0;

    /* A file's count of frames in which Circle is a menu's own closing is no longer than ours: it asks again. */
    save();
    memcpy(&state_buffer[RECENT_AT], &(s32){0x7FFFFFFF}, 4);
    load();
    wheel(0), wheel(0), wheel(0);
    circle();
    EXPECT(wheel(0));
    wheel(0);
    wheel(PAD_BUTTON_CANCEL);
    EXPECT(!wheel(0));

    /* A state without it closes it. */
    save();
    circle();
    EXPECT(wheel(0));
    load();
    EXPECT(!wheel(0));

    /* Switched off as the state is loaded, it is not asked. */
    circle();
    EXPECT(wheel(0));
    save();
    confirming = 0;
    load();
    EXPECT(!wheel(0));
    confirming = 1;
}

/* What a process leaves another: a state. */
typedef struct {
    unsigned char buffer[sizeof(state_buffer)];
    u16 ramps[8][16];
    DuelEffectChannel box;
} StateFile;
static StateFile *file;
static void in_a_process(void (*run)(void))
{
    int status = 1;
    pid_t child = fork();
    if (!child) {
        run();
        _exit(failures != 0);
    }
    EXPECT(child > 0 && waitpid(child, &status, 0) == child && status == 0);
}
static void write_file(void)
{
    save();
    memcpy(file->buffer, state_buffer, sizeof(state_buffer));
    memcpy(file->ramps, state_ramps, sizeof(state_ramps));
    file->box = state_box;
}
static void load_file(void)
{
    memcpy(state_buffer, file->buffer, sizeof(state_buffer));
    memcpy(state_ramps, file->ramps, sizeof(state_ramps));
    state_box = file->box;
    load();
}
static void makes_both(void)
{
    box->color_index = 2;
    text_command(NAME);
    circle();
    wheel(0);
    write_file();
}
/* One that never opened the question has its art in the state's video memory. */
static void goes_on(void)
{
    load_file();
    EXPECT(box->color_index == 7 && RAMP(7)[15] == 0x781E);
    EXPECT(wheel(0) && framed);
}
/* One whose file has nothing for the name's colour, which is empty on the disc: the name is there still, also once its box is
 * on the description, until the colours are off. */
static void has_another_file(void)
{
    int i;
    ini = "[Colors]\ngreen = 3 (0,255,0)\n[cards]\n1 = green\n";
    load_file();
    for (i = 0; i < 3; i++) {
        mod.frame();
        EXPECT(box->color_index == (i < 2 ? 7 : 2) && RAMP(7)[15] == 0x781E);
        if (i == 1) text_command(DESCRIPTION);
    }
    text_command(NAME);
    EXPECT(box->color_index == 3 && RAMP(3)[15] == 30 << 5);
    colored = 0;
    mod.frame();
    EXPECT(empty(RAMP(7)) && RAMP(3)[15] == 30 * 0x421);
}

int main(void)
{
    static const MemoriesModHost host = {
        .api = MEMORIES_MOD_API, .log = host_log, .log_enabled = host_log_enabled, .setting = host_setting,
        .disc_file_start = host_disc_file_start, .disc_read = host_disc_read, .open_data = host_open_data,
        .hook = host_hook, .register_state = host_register_state};
    box = mmap((void *)0x80100000u, 0x10000, PROT_READ | PROT_WRITE, MAP_FIXED_NOREPLACE | MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (box == MAP_FAILED) {
        fprintf(stderr, "yamyi_load_test: skipped: no memory at the console's addresses\n");
        return 77;
    }
    for (int slot = 0; slot < 8; slot++) for (int i = 0; i < 16; i++) RAMP(slot)[i] = slot < 7 ? (u16)(i * 2 * 0x421) : 0;
    EXPECT(MemoriesModInit(&host, &mod) && buffer);
    file = mmap(NULL, sizeof(*file), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (file == MAP_FAILED) return 1;
    in_a_process(makes_both);
    in_a_process(goes_on);
    in_a_process(has_another_file);
    names();
    question();
    if (failures) return 1;
    puts("yamyi_load_test: ok");
    return 0;
}
