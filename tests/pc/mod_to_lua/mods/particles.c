/* Sparks when damage is dealt: emitters, gravity, fading, a rewind-safe state. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PARTICLES 48
typedef struct { float x, y; } Vec2;
typedef struct {
    Vec2 position, velocity;
    float life, decay;
    u32 color;
    u8 size, layer;
} Particle;
typedef struct { Vec2 at; int rate; float spread; u32 from, to; s16 left; } Emitter;

static struct {
    Particle particles[MAX_PARTICLES];
    int count;
    Emitter emitters[3];
    u32 seed;
    int emitted, dropped;
    float wind;
} state;
static const MemoriesModHost *host;
static int sound = -1;

static u32 draw(void) { return state.seed = state.seed * 1664525u + 1013904223u; }
static float unit(void) { return (draw() >> 8) / 16777216.0f; }
static float range(float low, float high) { return low + (high - low) * unit(); }
static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

static u32 blend(u32 a, u32 b, float t)
{
    u32 out = 0;
    int shift;
    for (shift = 0; shift <= 16; shift += 8) {
        const int from = a >> shift & 0xFF, to = b >> shift & 0xFF;
        out |= (u32)(from + (int)((to - from) * clamp01(t))) << shift;
    }
    return out;
}

static Vec2 add(Vec2 a, Vec2 b) { Vec2 c = { a.x + b.x, a.y + b.y }; return c; }
static Vec2 scale(Vec2 v, float by) { v.x *= by; v.y *= by; return v; }

static Particle *spawn(const Emitter *from)
{
    Particle *p;
    float angle, speed;
    if (state.count == MAX_PARTICLES) { state.dropped++; return NULL; }
    p = &state.particles[state.count++];
    angle = range(-from->spread, from->spread) - 1.5707963f;
    speed = range(1.0f, 4.0f);
    *p = (Particle){ .position = from->at, .life = 1.0f, .decay = range(0.01f, 0.05f) };
    p->velocity.x = cosf(angle) * speed;
    p->velocity.y = sinf(angle) * speed;
    p->color = blend(from->from, from->to, unit());
    p->size = 2 + draw() % 5;
    p->layer = draw() >> 30;
    state.emitted++;
    return p;
}

static void update(void)
{
    static const Vec2 gravity = { 0.0f, 0.12f };
    int i = 0;
    while (i < state.count) {
        Particle *p = &state.particles[i];
        p->velocity = add(p->velocity, gravity);
        p->velocity.x += state.wind * 0.01f;
        p->position = add(p->position, p->velocity);
        if (p->position.y > 470 && p->velocity.y > 0) { p->position.y = 940 - p->position.y; p->velocity = scale(p->velocity, -0.5f); p->velocity.x = -p->velocity.x; }
        p->life -= p->decay;
        if (p->life <= 0 || p->position.x < -10 || p->position.x > 650) *p = state.particles[--state.count];
        else i++;
    }
}

static int by_layer(const void *left, const void *right)
{
    const Particle *a = *(const Particle *const *)left, *b = *(const Particle *const *)right;
    if (a->layer != b->layer) return a->layer - b->layer;
    return a < b ? -1 : a > b;
}

static void make_sound(void)
{
    static s16 samples[256];
    int i;
    for (i = 0; i < 256; i++) samples[i] = (s16)(sinf(i * 0.2f) * 12000 * (256 - i) / 256);
    sound = host->sound_add(host, samples, 256, 1, 11025);
}

static void on_damage(MemoriesModEvent *event)
{
    Emitter *e;
    if (event->phase != MEMORIES_AFTER || event->result <= 0) return;
    e = &state.emitters[event->a & 1];
    e->left += event->b / 100 + 1;
    e->rate = 1 + event->b / 1500;
    e->spread = event->b * 0.0004f;
    if (sound >= 0) host->sound_play(host, sound, 128 + event->b % 128, event->a ? 64 : -64);
}

static void frame(void)
{
    int i, k;
    if (sound < 0) make_sound();
    state.wind += (host->pad(host, 0) & 0x20 ? 1 : 0) - (host->pad(host, 0) & 0x80 ? 1 : 0);
    state.wind *= 0.98f;
    for (i = 0; i < 3; i++) {
        Emitter *e = state.emitters + i;
        for (k = 0; k < e->rate && e->left > 0; k++, e->left--) spawn(e);
    }
    if (host->pad(host, 0) & 0x4000) state.emitters[2].left = 3;
    update();
}

static void overlay(void)
{
    const Particle *order[MAX_PARTICLES];
    char line[96];
    int i;
    for (i = 0; i < state.count; i++) order[i] = &state.particles[i];
    for (i = 1; i < state.count; i++) { int k; for (k = i; k > 0 && by_layer(&order[k - 1], &order[k]) > 0; k--) { const Particle *moved = order[k]; order[k] = order[k - 1]; order[k - 1] = moved; } }
    for (i = 0; i < state.count; i++) {
        const Particle *p = order[i];
        host->fill(host, (int)p->position.x - p->size / 2, (int)(p->position.y + 0.5f), p->size, p->size, p->color, (unsigned)(p->life * 255));
    }
    snprintf(line, sizeof line, "%d live, %d made, %d lost, wind %.2f, energy %.3f", state.count, state.emitted, state.dropped, state.wind,
             state.count ? sqrtf(state.particles[0].velocity.x * state.particles[0].velocity.x + state.particles[0].velocity.y * state.particles[0].velocity.y) : 0.0);
    host->draw_text(host, 10, 470, line, 0xFFFFFF, 1);
}

static void reset(void) { sound = -1; host->log(host, "back to %d", state.count); }

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    state.seed = 42;
    state.emitters[0] = (Emitter){ { 160, 400 }, 1, 0.5f, 0xFFFF00, 0xFF2000, 0 };
    state.emitters[1] = (Emitter){ { 480, 100 }, 1, 0.5f, 0x00FFFF, 0x2000FF, 0 };
    state.emitters[2] = (Emitter){ .at = { 320, 240 }, .rate = 2, .spread = 3.14f, .from = 0xFFFFFF, .to = 0x808080 };
    if (!host->register_state(host, &state, sizeof state, 1)) return 0;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->overlay = overlay;
    mod->reset = reset;
    return 1 + 0 * host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, on_damage);
}
