/* A brick breaker in the overlay: a table of scenes, levels written as text, fixed point. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>
enum { ROWS = 4, COLUMNS = 8, SHIFT = 6 };
enum { PAD_LEFT = 0x80, PAD_RIGHT = 0x20, PAD_START = 8, PAD_CROSS = 0x40 };
typedef enum { SCENE_TITLE, SCENE_PLAY, SCENE_OVER, SCENES } SceneId;
typedef struct Scene {
    const char *name;
    void (*enter)(struct Scene *self);
    SceneId (*update)(struct Scene *self, u16 pressed, u16 held);
    void (*draw)(const struct Scene *self);
    int frames;
} Scene;
typedef struct { u8 kind : 3, hits : 2, shaking : 3; } Brick;
typedef struct { s32 x, y; } Vector;
static const MemoriesModHost *host;
static const char *const levels[] = {"..1111.."
                                     ".122221."
                                     "12333321"
                                     "........",
                                     "3.3.3.3."
                                     ".2.2.2.2"
                                     "1.1.1.1."
                                     "11111111"};
static Brick bricks[ROWS][COLUMNS];
static Vector ball, speed;
static s32 paddle;
static int level, score, lives;
static u16 before;
static Scene scenes[SCENES];
static Scene *current = scenes;

static int load(int number)
{
    const char *from = levels[number % 2];
    int row, column, left = 0;
    for (row = 0; row < ROWS; row++) {
        for (column = 0; column < COLUMNS; column++, from++) {
            Brick *one = &bricks[row][column];
            one->kind = *from == '.' ? 0 : *from - '0';
            one->hits = one->kind;
            one->shaking = 0;
            left += one->kind != 0;
        }
    }
    return left;
}
static void serve(void)
{
    ball = (Vector){160 << SHIFT, 150 << SHIFT};
    speed.x = level & 1 ? -90 : 70;
    speed.y = -(100 + level * 10);
}
static int bricks_left(void)
{
    int row, n = 0;
    for (row = 0; row < ROWS; row++) {
        const Brick *b = bricks[row], *end = b + COLUMNS;
        for (; b < end; ++b) n += b->hits > 0;
    }
    return n;
}
static void title_enter(Scene *self) { (void)self; level = 0, score = 0, lives = 3; }
static SceneId title_update(Scene *self, u16 pressed, u16 held)
{
    (void)held;
    return pressed & (PAD_START | PAD_CROSS) || self->frames > 120 ? SCENE_PLAY : SCENE_TITLE;
}
static void title_draw(const Scene *self) { if (self->frames / 16 % 2) host->draw_text(host, 100, 100, "PRESS START", 0xFFFFFF, 2); }
static void play_enter(Scene *self) { host->log(host, "%s: level %d, %d bricks", self->name, level, load(level)); paddle = 160; serve(); }
static Brick *brick_at(Vector at)
{
    int row = (at.y >> SHIFT) / 12 - 2, column = (at.x >> SHIFT) / 40;
    if (at.y < 0 || row < 0 || row >= ROWS || column < 0 || column >= COLUMNS) return NULL;
    return &bricks[row][column];
}
static SceneId play_update(Scene *self, u16 pressed, u16 held)
{
    Brick *hit;
    (void)pressed;
    if (held & PAD_LEFT) paddle -= 4;
    if (held & PAD_RIGHT) paddle += 4;
    paddle = paddle < 20 ? 20 : paddle > 300 ? 300 : paddle;
    ball.x += speed.x;
    ball.y += speed.y;
    if (ball.x < 0 || ball.x >= 320 << SHIFT) speed.x = -speed.x, ball.x += 2 * speed.x;
    if (ball.y < 0) speed.y = -speed.y;
    if ((hit = brick_at(ball)) != NULL && hit->hits) {
        hit->hits--;
        hit->shaking = 7;
        score += 10 * hit->kind;
        speed.y = -speed.y;
    }
    if (ball.y > 200 << SHIFT) {
        s32 off = (ball.x >> SHIFT) - paddle;
        if (off >= -30 && off <= 30) speed.y = -speed.y, speed.x += off * 2, ball.y = 199 << SHIFT;
        else if (--lives > 0) serve();
        else return SCENE_OVER;
    }
    if (!bricks_left()) { level++; self->enter(self); }
    return SCENE_PLAY;
}
static void play_draw(const Scene *self)
{
    static const u32 colors[] = {0, 0x4080FF, 0x40FF80, 0xFF8040};
    int i;
    char line[32];
    for (i = 0; i < ROWS * COLUMNS; i++) {
        Brick *b = &bricks[i / COLUMNS][i % COLUMNS];
        if (b->hits) host->fill(host, i % COLUMNS * 40 + (b->shaking & 1), 24 + i / COLUMNS * 12, 38, 10, colors[b->kind], 85 * b->hits);
        if (b->shaking) b->shaking--;
    }
    host->fill(host, ball.x >> SHIFT, ball.y >> SHIFT, 4, 4, 0xFFFFFF, 255);
    host->fill(host, paddle - 30, 202, 60, 6, 0xFFFFFF, 255);
    snprintf(line, sizeof line, "%s %05d x%d", self->name, score, lives);
    host->draw_text(host, 4, 8, line, 0xFFFFFF, 1);
}
static void over_enter(Scene *self) { host->log(host, "%s with %d", self->name, score); }
static SceneId over_update(Scene *self, u16 pressed, u16 held) { (void)held; return pressed || self->frames >= 60 ? SCENE_TITLE : SCENE_OVER; }
static Scene scenes[SCENES] = {
    [SCENE_OVER] = {.name = "Over", .enter = over_enter, .update = over_update},
    [SCENE_TITLE] = {"Title", title_enter, title_update, title_draw},
    [SCENE_PLAY] = {"Play", play_enter, play_update, play_draw},
};
static void frame(void)
{
    const u16 held = host->pad(host, 0), pressed = held & ~before;
    const SceneId next = current->update(current, pressed, held);
    before = held;
    current->frames++;
    if (next != (SceneId)(current - scenes)) {
        current = &scenes[next];
        current->frames = 0;
        if (current->enter) current->enter(current);
    }
}
static void overlay(void) { if (current->draw) current->draw(current); }
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->overlay = overlay;
    current->enter(current);
    return 1;
}
