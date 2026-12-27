/* Drives a whole mod and the script it was converted to with the same pads, keys, events and calls of the game, side by side, and compares
 * all that either tells its host at every frame: lines of the log, drawings, sounds, files, and the "game's" memory (test_mod_to_lua.py). */
#define _GNU_SOURCE
#include "pieces/pieces.h"
#include "pc/mods/modapi.h"
#include "pc/mods/lua_game.h"
#include "pc/mods/lua_runtime.h"
#include "pc/mods/lua_yfm.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>

extern int MemoriesModInit(const MemoriesModHost *host, MemoriesMod *mod);
static int side; /* 0 the C, 1 the script */

/* --- what each side told ------------------------------------------------- */

static char told[2][1 << 16];
static size_t used[2];
static void tell(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    if (used[side] < sizeof told[0] - 600) used[side] += vsnprintf(told[side] + used[side], 600, format, arguments);
    va_end(arguments);
    if (used[side] < sizeof told[0] - 1) told[side][used[side]++] = '\n';
    told[side][used[side]] = 0;
}

/* --- the game: what can be hooked goes through what is in its place for the side whose turn it is ---- */

TestRecord gTest_aRecords[RECORDS];
TestRecord *G32 gTest_pFirst;
u16 gTest_wFlags;
s8 gTest_bSigned;
s32 gTest_adwNumbers[8];
u8 gTest_abText[32];
typedef s32 (*Call)(s32, s32, s32);
static s32 hsl_itself(s32 a, s32 b, s32 c) { return (a & 0xFFFF) * 3 + (b & 0xFFF) - c; }
static s32 toward_itself(s32 a, s32 b, s32 c) { return a < b ? a + c : a - c; }
static s32 view_itself(s32 a, s32 b, s32 c) { return (a & 0xFFFF) * 3 + (b & 0xFFFF) - c; }
static s32 fade_itself(s32 a, s32 b, s32 c) { return a + b + c; }
static struct { const char *name; Call itself, now[2]; } calls[] = {
    {"Color_HslToBgr555Pixel", hsl_itself, {0}}, {"DisplayObject_StepToward", toward_itself, {0}}, {"Model_SeparateViewFromSlots", view_itself, {0}},
    {"SD_EnqueueCdFade", fade_itself, {0}},
};
#define CALLS (int)(sizeof calls / sizeof *calls)
static s32 call(int which, s32 a, s32 b, s32 c) { return (calls[which].now[side] ? calls[which].now[side] : calls[which].itself)(a, b, c); }
s32 Color_HslToBgr555Pixel(s32 a, s32 b, s32 c) { return call(0, a, b, c); }
s32 DisplayObject_StepToward(s32 a, s32 b, s32 c) { return call(1, a, b, c); }
s32 Model_SeparateViewFromSlots(s32 a, s32 b, s32 c) { return call(2, a, b, c); }
s32 SD_EnqueueCdFade(s32 a, s32 b, s32 c) { return call(3, a, b, c); }
static const Call outside[] = {Color_HslToBgr555Pixel, DisplayObject_StepToward, Model_SeparateViewFromSlots, SD_EnqueueCdFade};

static void *lookup(const char *name)
{
    static const struct { const char *name; void *at; } data[] = {
        {"gTest_aRecords", gTest_aRecords}, {"gTest_pFirst", &gTest_pFirst}, {"gTest_wFlags", &gTest_wFlags}, {"gTest_bSigned", &gTest_bSigned},
        {"gTest_adwNumbers", gTest_adwNumbers}, {"gTest_abText", gTest_abText}};
    for (size_t i = 0; i < sizeof data / sizeof *data; i++) if (!strcmp(data[i].name, name)) return data[i].at;
    for (int i = 0; i < CALLS; i++) if (!strcmp(calls[i].name, name)) return (void *)outside[i];
    return NULL;
}
static int take(void *function, void *replacement, void **original)
{
    for (int i = 0; i < CALLS; i++) {
        if (function != (void *)outside[i]) continue;
        calls[i].now[side] = (Call)replacement;
        if (original) *original = (void *)calls[i].itself;
        return i + 1;
    }
    return 0;
}
typedef struct { TestRecord records[RECORDS]; u32 first; s32 flags, sign, numbers[8]; u8 text[32]; } Memory;
static Memory memory[2]; /* each side's own */
static void memory_in(void)
{
    const Memory *m = &memory[side];
    memcpy(gTest_aRecords, m->records, sizeof m->records), gTest_pFirst = (TestRecord *)(uintptr_t)m->first;
    gTest_wFlags = (u16)m->flags, gTest_bSigned = (s8)m->sign;
    memcpy(gTest_adwNumbers, m->numbers, sizeof m->numbers), memcpy(gTest_abText, m->text, sizeof m->text);
}
static void memory_out(void)
{
    Memory *m = &memory[side];
    memcpy(m->records, gTest_aRecords, sizeof m->records), m->first = (u32)(uintptr_t)gTest_pFirst;
    m->flags = gTest_wFlags, m->sign = gTest_bSigned;
    memcpy(m->numbers, gTest_adwNumbers, sizeof m->numbers), memcpy(m->text, gTest_abText, sizeof m->text);
}

/* --- what both hosts do -------------------------------------------------- */

static u16 pad, pad1;
/* Built with -Drand=mod_rand -Dsrand=mod_srand: each side has its own, and both begin alike. */
static u32 rand_seed[2] = {1, 1}, run_seed;
int mod_rand(void) { rand_seed[side] = rand_seed[side] * 1103515245u + 12345u; return (int)(rand_seed[side] / 65536u % 32768u); }
void mod_srand(unsigned s) { rand_seed[side] = s; }
static int lua_rand(void *context) { (void)context; return mod_rand(); }
/* What a player may have set: with the first seed the mod's own fallbacks. */
static int vary(const char *key, int fallback)
{
    u32 h = run_seed * 2654435761u;
    if (!strncmp(key, "big_", 4)) return run_seed == 1 ? fallback : (int)(run_seed * 5000011u & 0xFFFFFF);
    while (*key) h = h * 31 + (unsigned char)*key++;
    h ^= h >> 15;
    return run_seed <= 1 || h % 3 == 0 ? fallback : h % 3 == 1 ? (int)(h >> 8 & 7) : fallback + 1;
}
/* A file's length and a number made of its bytes. */
static void one_file(char *out, const char *path)
{
    FILE *f = fopen(path, "rb"); int c; u32 h = 5381; long n = 0;
    if (f) { while ((c = getc(f)) != EOF) h = h * 33 ^ c, n++; fclose(f); }
    sprintf(out, "%ld:%08x", f ? n : -1, h);
}
static int ending, name_count, opened;
static char names[32][64];
static int files_differ(const char *folder, char *why)
{
    for (int i = 0; i < name_count; i++) {
        if (!ending && !strcmp(names[i], "log.txt")) continue; /* one that is open all the time: a script writes it at the end */
        char a[1200], x[40], y[40];
        snprintf(a, sizeof a, "%s/c-%s", folder, names[i]), one_file(x, a);
        snprintf(a, sizeof a, "%s/lua-%s", folder, names[i]), one_file(y, a);
        if (strcmp(x, y)) return sprintf(why, "file %s: C %s, Lua %s", names[i], x, y), 1;
    }
    return 0;
}
static int keys[16], key_count, key_at[2];
static const char *folder;
static int sounds[2];
static void *open_file(const char *name, const char *mode)
{
    char path[1024];
    int i;
    for (i = 0; i < name_count && strcmp(names[i], name); i++) {}
    if (i == name_count && i < 32) strcpy(names[name_count++], name);
    opened |= strcmp(name, "log.txt") != 0;
    snprintf(path, sizeof path, "%s/%s-%s", folder, side ? "lua" : "c", name);
    if (strcmp(name, "log.txt")) tell("open %s %c", name, *mode); /* the script's are always binary */
    return fopen(path, mode);
}
static void text_at(int x, int middle, const char *text, unsigned long rgb, int scale) { tell("text %d %d %06lX %d \"%s\"", x, middle, rgb & 0xFFFFFF, scale, text); }
static int width_of(const char *text, int scale) { return (int)strlen(text) * 6 * scale; }
static void filled(int x, int y, int w, int h, unsigned long rgb, unsigned alpha) { tell("fill %d %d %d %d %06lX %u", x, y, w, h, rgb & 0xFFFFFF, alpha); }
static int sound_new(const s16 *samples, size_t frames, int channels, unsigned rate)
{
    unsigned sum = 0;
    for (size_t i = 0; i < frames * channels; i++) sum = sum * 31 + (u16)samples[i];
    tell("sound %u of %d at %u: %u", (unsigned)frames, channels, rate, sum);
    return ++sounds[side];
}
static int next_key(void) { return key_at[side] < key_count ? keys[key_at[side]++] : 0; }

static struct { unsigned event; int priority, phase, handler; MemoriesModCallback callback; } heard[2][16];
static int hearing[2];
static int hear(unsigned event, int priority, int phase, int handler, MemoriesModCallback callback)
{
    int at = hearing[side]++;
    if (at >= 16) return 0;
    for (; at > 0 && heard[side][at - 1].priority < priority; at--) heard[side][at] = heard[side][at - 1];
    heard[side][at].event = event, heard[side][at].priority = priority, heard[side][at].phase = phase, heard[side][at].handler = handler;
    heard[side][at].callback = callback;
    return hearing[side];
}

/* --- the C's host --------------------------------------------------------- */

#define H const MemoriesModHost *host
static void c_log(H, const char *format, ...)
{
    char line[512];
    va_list arguments;
    (void)host;
    va_start(arguments, format);
    vsnprintf(line, sizeof line, format, arguments);
    va_end(arguments);
    tell("log %s", line);
}
static int c_log_enabled(H) { (void)host; return 1; }
static int c_applied(H) { (void)host; return 1; }
static int c_setting(H, const char *key, int fallback) { (void)host; return vary(key, fallback); }
static FILE *c_open(H, const char *name, const char *mode) { (void)host; return open_file(name, mode); }
static unsigned short c_pad(H, int port) { (void)host; return port ? pad1 : pad; }
static int c_subscribe(H, unsigned event, int priority, MemoriesModCallback callback) { (void)host; return hear(event, priority, -1, 0, callback); }
static void *state;
static size_t state_size;
static int c_state(H, void *data, size_t size, unsigned version) { (void)host, (void)version; state = data, state_size = size; return 1; }
static int c_hook(H, void *function, void *replacement, void **original) { (void)host; return take(function, replacement, original); }
static void c_size(H, int *w, int *h, int *scale) { (void)host; *w = 640, *h = 480; if (scale) *scale = 1; }
static void c_text(H, int x, int middle, const char *text, uint32_t rgb, int scale) { (void)host; text_at(x, middle, text, rgb, scale); }
static int c_width(H, const char *text, int scale) { (void)host; return width_of(text, scale); }
static void c_fill(H, int x, int y, int w, int h, uint32_t rgb, unsigned alpha) { (void)host; filled(x, y, w, h, rgb, alpha); }
static int c_sound_add(H, const int16_t *samples, size_t frames, int channels, unsigned rate) { (void)host; return sound_new(samples, frames, channels, rate); }
static int held(int n, int low, int high) { return n < low ? low : n > high ? high : n; }
static int c_sound_play(H, int sound, int volume, int pan) { (void)host; tell("play %d %d %d", sound, held(volume, 0, 255), held(pan, -128, 128)); return 1; }
static void c_capture(H, int on) { (void)host; tell("typing %d", on); }
static int c_key(H) { (void)host; return next_key(); }

/* --- the script's ----------------------------------------------------------- */

#define C void *context
static void lua_log(C, const char *text) { (void)context; tell("log %s", text); }
static int lua_log_enabled(C) { (void)context; return 1; }
static int lua_setting(C, const char *key, int fallback) { (void)context; return vary(key, fallback); }
static void *lua_open(C, const char *name, const char *mode) { (void)context; return open_file(name, mode); }
static int lua_shut(C, void *file) { (void)context; return fclose(file); }
static size_t lua_read(C, void *file, void *out, size_t size) { (void)context; return fread(out, 1, size, file); }
static size_t lua_write(C, void *file, const void *data, size_t size) { (void)context; return fwrite(data, 1, size, file); }
static unsigned short lua_pad(C, int port) { (void)context; return port ? pad1 : pad; }
static void lua_size(C, int *w, int *h, int *scale) { (void)context; *w = 640, *h = 480; if (scale) *scale = 1; }
static void lua_text(C, int x, int middle, const char *text, unsigned long rgb, int scale) { (void)context; text_at(x, middle, text, rgb, scale); }
static int lua_width(C, const char *text, int scale) { (void)context; return width_of(text, scale); }
static void lua_fill(C, int x, int y, int w, int h, unsigned long rgb, unsigned alpha) { (void)context; filled(x, y, w, h, rgb, alpha); }
static int lua_subscribe(C, unsigned event, int phase, int priority, int handler) { (void)context; return hear(event, priority, phase, handler, NULL); }
static int lua_sound_new(C, const short *samples, size_t frames, int channels, unsigned rate, char *why, size_t size)
{
    (void)context, (void)why, (void)size;
    return sound_new(samples, frames, channels, rate);
}
static int lua_sound_play(C, int sound, int volume, int pan) { (void)context; tell("play %d %d %d", sound, volume, pan); return 1; }
static void lua_sound_free(C, int sound) { (void)context, (void)sound; }
static void lua_typing(C, int on) { (void)context; tell("typing %d", on); }
static int lua_key(C) { (void)context; return next_key(); }
static int game_hook(MemoriesLua *lua, void *function, void *replacement, void **original) { (void)lua; return take(function, replacement, original); }
static void game_unhook(MemoriesLua *lua, int token) { (void)lua, (void)token; }
static int game_allowed(MemoriesLua *lua) { (void)lua; return 1; }
static int game_no_frame(void) { return 0; }
static void game_failed(MemoriesLua *lua) { (void)lua; }

/* --- the game's frames --------------------------------------------------- */

static unsigned long long seed = 1;
static u32 draw(void) { seed = seed * 6364136223846793005ull + 1442695040888963407ull; return (u32)(seed >> 32); }
static MemoriesLua *lua;
static void happens(const MemoriesModEvent *what) /* as Mods_Dispatch: the first that handles it ends it, and nobody changes what is over */
{
    MemoriesModEvent event = *what;
    for (int phase = MEMORIES_BEFORE; phase <= MEMORIES_AFTER; phase++) {
        event.phase = phase;
        for (int i = 0; i < hearing[side]; i++) {
            const MemoriesModEvent before = event;
            if (heard[side][i].event != event.type || heard[side][i].phase >= 0 && heard[side][i].phase != phase) continue;
            if (side) MemoriesLuaYfm_Event(lua, heard[1][i].handler, &event);
            else heard[0][i].callback(&event);
            event.type = before.type, event.phase = before.phase;
            if (phase == MEMORIES_AFTER) event = before;
            else if (event.handled) break;
        }
        if (phase == MEMORIES_BEFORE) {
            if (event.type == MEMORIES_EVENT_DAMAGE) { /* as Mods_DamageLife */
                if (event.b < 0) event.b = 0;
                event.result = event.result < 0 ? 0 : event.result > 65535 ? 65535 : event.result;
            }
            tell("event %u: %d %d %d, %d", event.type, event.a, event.b, event.handled, event.handled ? event.result : 0);
            if (!event.handled) event.result = event.type == MEMORIES_EVENT_DAMAGE ? 8000 - event.b : (event.a * 7 + event.b) % 5 * 100;
            event.handled = 0;
        }
    }
}
static const char *const typed[] = {"set a 12", "sum a 5 0x10", "echo one  two three four five", "beep", "beep 90 1", "help", "set", "what", "   ", "set b -7", "sum a b b", "echo"};

int main(int argc, char **argv)
{
    static const LuaGameHost game = {lookup, game_hook, game_unhook, game_allowed, game_failed, game_no_frame};
    static MemoriesModHost host;
    static MemoriesMod mod;
    static MemoriesLuaHost lua_host;
    static unsigned char kept[2][65536];
    const int frames = argc > 2 ? atoi(argv[2]) : 3000;
    const char *text = "";
    char why[200];
    int kept_any = 0;
    if (argc < 2) return 2;
    folder = argv[1];
    if (argc > 3) run_seed = (u32)atoi(argv[3]), seed = run_seed;
    host.api = MEMORIES_MOD_API, host.id = "mod", host.log = c_log, host.log_enabled = c_log_enabled, host.applied = c_applied, host.setting = c_setting;
    host.open_data = c_open, host.pad = c_pad, host.subscribe = c_subscribe, host.register_state = c_state, host.hook = c_hook, host.overlay_size = c_size;
    host.draw_text = c_text, host.text_width = c_width, host.fill = c_fill, host.sound_add = c_sound_add, host.sound_play = c_sound_play;
    host.text_capture = c_capture, host.text_key = c_key;
    lua_host.mod_id = "mod", lua_host.mod_directory = folder, lua_host.log = lua_log, lua_host.log_enabled = lua_log_enabled, lua_host.setting = lua_setting;
    lua_host.open_data = lua_open, lua_host.close_data = lua_shut, lua_host.read_data = lua_read, lua_host.write_data = lua_write, lua_host.pad = lua_pad;
    lua_host.overlay_size = lua_size, lua_host.draw_text = lua_text, lua_host.text_width = lua_width, lua_host.fill = lua_fill;
    lua_host.subscribe = lua_subscribe, lua_host.sound_new = lua_sound_new, lua_host.sound_play = lua_sound_play, lua_host.sound_free = lua_sound_free;
    lua_host.rand = lua_rand, lua_host.typing = lua_typing, lua_host.key = lua_key;
    for (int i = 0; i < RECORDS; i++) {
        TestRecord *r = &gTest_aRecords[i];
        r->a = (s16)draw(), r->b = (u8)draw(), r->c = (s8)draw(), r->d = (s32)draw(), r->low = draw(), r->middle = draw(), r->high = draw();
        r->next = i + 1 < RECORDS ? r + 1 : NULL;
        for (int k = 0; k < 4; k++) r->list[k] = (u16)draw(), r->at[k & 1].x = (s16)draw(), r->at[k & 1].y = (s16)draw();
    }
    gTest_pFirst = gTest_aRecords;
    strcpy((char *)gTest_abText, "A text in the game");
    for (side = 0; side < 2; side++) memory_out();
    for (side = 0; side < 2; side++) {
        FILE *old = open_file("notes.txt", "w");
        if (old) fputs("# from a run before\nblow = 2\npairs=1\nnobody = 3\n", old), fclose(old);
        used[side] = 0;
    }
    side = 0, memory_in();
    if (!MemoriesModInit(&host, &mod)) return printf("the mod does not load\n"), 2;
    memory_out(), side = 1, memory_in();
    LuaGame_SetHost(&game);
    lua = MemoriesLua_New(&lua_host, 0);
    if (!MemoriesLua_Load(lua, "main.lua", MEMORIES_LUA_LOAD_BUDGET)) return printf("the script does not load: %s\n", MemoriesLua_Status(lua)->why), 1;
    memory_out();
    for (int frame = 0; frame < frames; frame++) {
        MemoriesModEvent events[2];
        int arguments[6], how_many = 0, which = (int)(draw() % CALLS);
            if (strcmp(told[0], told[1]) || memcmp(&memory[0], &memory[1], sizeof memory[0])) {
            const char *c = told[0], *l = told[1], *line = c;
            while (*c && *c == *l) { if (*c == '\n') line = c + 1; c++, l++; }
            printf("frame %d: not the same%s\n  C   %.120s\n  Lua %.120s\n", frame, strcmp(told[0], told[1]) ? "" : ": the game's memory", line, told[1] + (line - told[0]));
            return 1;
        }
        if (draw() % 5 == 0) pad = (u16)(draw() % 3 ? 1u << draw() % 16 : draw() % 4 ? 0 : draw() & draw());
        if (draw() % 9 == 0) pad1 = (u16)(draw() & draw() & draw());
        const int keep = draw() % 170 == 0, back = draw() % 170 == 0 && kept_any, twice = draw() % 10 == 0;
        kept_any |= keep;
        if (opened && files_differ(folder, why)) return printf("frame %d: %s\n", frame, why), 1;
        opened = 0;
        for (key_count = 0; key_count < 2 && draw() % 2;) {
            if (!*text) text = typed[draw() % (sizeof typed / sizeof *typed)], keys[key_count++] = draw() % 9 ? 13 : 8;
            else keys[key_count++] = *text++;
        }
        if (draw() % 12 == 0) events[how_many++] = (MemoriesModEvent){MEMORIES_EVENT_DAMAGE, 0, (int)(draw() % 5 == 0), (int)(draw() % 4 ? draw() % 3000 : draw() % 9000), 0, 8000, 0};
        if (draw() % 25 == 0) events[how_many++] = (MemoriesModEvent){MEMORIES_EVENT_FUSION, 0, (int)(draw() % 9), (int)(draw() % 9), 0, 0, 0};
        for (int i = 0; i < 6; i++) arguments[i] = (int)(draw() % (i % 3 == 2 ? 9 : 40)) - (draw() % 8 == 0 ? 20 : 0);
        for (side = 0; side < 2; side++) {
            used[side] = 0, told[side][0] = 0, key_at[side] = 0;
            memory_in();
            if (keep && state) { /* a save state, and at some later frame back to it */
                if (side) MemoriesLuaYfm_PackState(lua, kept[1], sizeof kept[1]);
                else memcpy(kept[0], state, state_size);
            }
            if (back) {
                if (side) {
                    if (state) MemoriesLuaYfm_UnpackState(lua, kept[1], sizeof kept[1]);
                    MemoriesLua_Call(lua, "reset", MEMORIES_LUA_CALLBACK_BUDGET);
                } else {
                    if (state) memcpy(state, kept[0], state_size);
                    if (mod.reset) mod.reset();
                }
            }
            if (side) MemoriesLua_Call(lua, "frame", MEMORIES_LUA_CALLBACK_BUDGET);
            else if (mod.frame) mod.frame();
            for (int i = 0; i < how_many; i++) happens(&events[i]);
            for (int i = 0; i < 6; i += 3) tell("%s: %d", calls[which].name, call(which, arguments[i], arguments[i + 1], arguments[i + 2]));
            if (side) MemoriesLua_Call(lua, "overlay", MEMORIES_LUA_CALLBACK_BUDGET);
            else if (mod.overlay) mod.overlay();
            if (twice) {
                if (side) MemoriesLua_Call(lua, "overlay", MEMORIES_LUA_CALLBACK_BUDGET);
                else if (mod.overlay) mod.overlay();
            }
            memory_out();
            if (side && !MemoriesLua_State(lua)) return printf("frame %d: the script ended: %s\n", frame, MemoriesLua_Status(lua)->why), 1;
        }
    }
    for (side = 0; side < 2; side++) {
        used[side] = 0, told[side][0] = 0, memory_in();
        if (side) MemoriesLua_Call(lua, "stop", MEMORIES_LUA_CALLBACK_BUDGET); else if (mod.shutdown) mod.shutdown();
    }
    if (strcmp(told[0], told[1])) return printf("at the end: not the same\n C %.300s\n Lua %.300s\n", told[0], told[1]), 1;
    ending = 1;
    if (files_differ(folder, why)) return printf("at the end: %s\n", why), 1;
    printf("%d frames: the same%s\n", frames, MemoriesLua_State(lua) ? "" : ", but ended");
    return 0;
}
