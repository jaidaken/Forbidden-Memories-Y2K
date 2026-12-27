/* A little lunar lander in 8.8 and 4.12 fixed point, PS1 style. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <stdlib.h>

typedef s16 fx8;                  /* 8.8 */
typedef s32 fx12;                 /* 20.12 */
#define ONE 4096
#define FX8(n) ((fx8)((n) * 256))
#define FMUL(a, b) ((fx12)(((s64)(a) * (b)) >> 12))
#define FDIV(a, b) ((fx12)(((s64)(a) << 12) / (b)))

typedef struct { s16 x, y; } Vec;
typedef struct {
    Vec pos, vel;                 /* 8.8 */
    u8 angle;                     /* 256 to a turn */
    s8 spin;
    u8 fuel, alpha;
    s16 heat;
    u16 distance;
} Ship;

static const MemoriesModHost *host;
static Ship ship;
static s16 sine[65];
static u8 terrain[64];
static u32 noise = 0x1234567;
static s32 gravity = 37;
static int landed, crashed;
static u8 r = 200, g = 100, b = 50;

static s32 rsin(int angle)
{
    angle &= 255;
    if (angle <= 64) return sine[angle];
    if (angle <= 128) return sine[128 - angle];
    if (angle <= 192) return -sine[angle - 128];
    return -sine[256 - angle];
}
static s32 rcos(int angle) { return rsin(angle + 64); }

static u32 isqrt(u32 value)
{
    u32 result = 0, bit = 1u << 30;
    while (bit > value) bit >>= 2;
    while (bit) {
        if (value >= result + bit) { value -= result + bit; result = (result >> 1) + bit; }
        else result >>= 1;
        bit >>= 2;
    }
    return result;
}

static s32 ratan(s32 y, s32 x)
{
    s32 abs_y = y < 0 ? -y : y, quotient, turn;
    if (!x && !y) return 0;
    abs_y |= 1;
    if (x >= 0) { quotient = FDIV(x - abs_y, x + abs_y); turn = 512; }
    else { quotient = FDIV(x + abs_y, abs_y - x); turn = 1536; }
    turn -= FMUL(quotient, 512);
    return (y < 0 ? -turn : turn) & 4095;
}

static u32 random_next(void)
{
    noise ^= noise << 13;
    noise ^= noise >> 17;
    noise ^= noise << 5;
    return noise;
}

static void build(void)
{
    int i;
    s32 height = 60 << 8;
    fx12 step = 0;
    /* Bhaskara's sine, so that there is no libm */
    for (i = 0; i <= 64; i++) {
        const s32 d = i * 180 / 128, p = d * (180 - d);
        sine[i] = (s16)(4 * p * ONE / (40500 - p));
    }
    for (i = 0; i < 64; i++) {
        step += (s32)(random_next() % 2048) - 1024;
        step = step * 7 / 8;
        height += step / 4;
        if (height < 20 << 8) height = 20 << 8;
        if (height > 120 << 8) height = 120 << 8;
        terrain[i] = height >> 8;
    }
}

static void reset_ship(void)
{
    ship = (Ship){ .pos = { FX8(20), FX8(4) }, .vel = { 120, 0 }, .angle = 192, .fuel = 250 };
    landed = crashed = 0;
}

static void thrust(Ship *s, int power)
{
    s->vel.x += FMUL(rcos(s->angle), power);
    s->vel.y += FMUL(rsin(s->angle), power);
    s->fuel -= power > 24 ? 2 : 1;
    s->heat += power * 40;
    s->alpha += 32;
}

static void step(Ship *s, u16 pad)
{
    int column, ground;
    if (pad & 0x80) s->spin -= 1;
    if (pad & 0x20) s->spin += 1;
    s->angle += s->spin;
    if (pad & 0x4000 && s->fuel) thrust(s, pad & 0x10 ? 40 : 20);
    else s->heat -= s->heat >> 4;
    s->alpha -= s->alpha >> 3;
    s->vel.y += gravity >> 3;
    s->vel.x = s->vel.x * 255 / 256;
    s->pos.x += s->vel.x >> 2;
    s->pos.y += s->vel.y >> 2;
    s->distance += abs(s->vel.x);
    column = ((u16)s->pos.x >> 8) / 4;
    ground = 200 - terrain[column];
    if ((s->pos.y >> 8) >= ground || s->pos.y < 0) {
        const u32 speed = isqrt((u32)(s->vel.x * s->vel.x + s->vel.y * s->vel.y));
        if (speed < 260 && (u8)(s->angle - 192 + 16) < 32) landed++;
        else crashed++;
        host->log(host, "%s at %u, angle %u, atan %d, far %u", landed ? "landed" : "crashed", speed, s->angle, ratan(s->vel.y, s->vel.x), s->distance);
    }
}

static void frame(void)
{
    const u16 pad = host->pad(host, 0);
    static u8 wait;
    if (landed | crashed) {
        if (++wait >= 40) { wait = 0; gravity = gravity * 9 / 8 % 97 + 20; reset_ship(); build(); }
        return;
    }
    step(&ship, pad);
    r += 3; g -= 5; b = (u8)(b * 3 + 1);
}

static void overlay(void)
{
    char line[80];
    const u32 color = r << 16 | g << 8 | b;
    int i;
    for (i = 0; i < 64; i++) host->fill(host, i * 10, 480 - terrain[i], 10, terrain[i], color, 255);
    host->fill(host, (ship.pos.x >> 8) * 5 / 2, ship.pos.y / 256, 6, 6, 0xFFFFFF, 255 - ship.alpha);
    snprintf(line, sizeof line, "v %+d.%02d %+d.%02d a%03u s%d f%u h%d", ship.vel.x / 256, abs(ship.vel.x % 256) * 100 / 256, ship.vel.y / 256,
             abs(ship.vel.y % 256) * 100 / 256, ship.angle, ship.spin, ship.fuel, ship.heat);
    host->draw_text(host, 4, 12, line, ship.fuel < 50 ? 0xFF0000 : ~color & 0xFFFFFF, 1);
}

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    noise += host->setting(host, "seed", 0);
    build();
    reset_ship();
    mod->api = 4;
    mod->frame = frame;
    mod->overlay = overlay;
    return 1;
}
