/*
 * Pad telemetry. Debounces the pad like a keypad matrix, timestamps edges
 * with a free running 16-bit tick, queues them in a power-of-two ring and
 * ships frames "over the wire" (the log) with a CRC, as our boards do.
 */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>

#define BIT(n)          (1U << (n))
#define RING_BITS       4u
#define RING_SIZE       BIT(RING_BITS)
#define RING_MASK       (RING_SIZE - 1u)
#define DEBOUNCE_TICKS  2u
#define TIMEOUT(now, t) ((s16)((u16)(now) - (u16)(t)) >= 0)
#define HI8(x)          ((u8)(((x) >> 8) & 0xFFu))
#define LO8(x)          ((u8)((x) & 0xFFu))

typedef struct { u8 id; u8 flags; u16 stamp; } edge_t;

typedef struct {
    volatile u8 head;
    volatile u8 tail;
    edge_t slot[RING_SIZE];
    u16 overruns;
} ring_t;

typedef struct {
    u32 enabled : 1;
    u32 mode    : 3;
    u32 level   : 4;
    s32 trim    : 6;
    u32 spare   : 2;
    u32 count   : 16;
} ctrl_t;

static const MemoriesModHost *hal;
static ring_t rx;
static ctrl_t ctrl;
static u16 tick;
static u16 deadline;
static u16 stable, candidate;
static u8 settle[16];
static u8 wire[32];
static u8 sequence;
static u32 errors;
static u8 blink_div;
static s8 temperature = -40;

static u16 crc16(const u8 *p, u8 len)
{
    u16 crc = 0xFFFFu;
    while (len--) {
        u8 i;
        crc ^= (u16)(*p++ << 8);
        for (i = 0; i < 8; i++)
            crc = (crc & 0x8000u) ? (u16)((crc << 1) ^ 0x1021u) : (u16)(crc << 1);
    }
    return crc;
}

static u8 checksum8(const u8 *p, u8 len)
{
    u8 sum = 0;
    while (len) { sum += *p++; len--; }
    return (u8)(~sum + 1);
}

static int ring_put(ring_t *r, edge_t e)
{
    const u8 next = (r->head + 1) & RING_MASK;
    if (next == r->tail) { r->overruns++; return -1; }
    r->slot[r->head] = e;
    r->head = next;
    return 0;
}

static int ring_get(ring_t *r, edge_t *out)
{
    if (r->head == r->tail) return 0;
    *out = r->slot[r->tail++];
    r->tail &= RING_MASK;
    return 1;
}

static inline u8 ring_used(const ring_t *r) { return (u8)(r->head - r->tail) & RING_MASK; }

static u8 rol8(u8 v, unsigned n) { return (u8)(v << n | v >> (8 - n)); }

static void debounce(u16 raw)
{
    u8 i;
    const u16 diff = raw ^ stable;
    for (i = 0; i < 16; i++) {
        const u16 mask = BIT(i);
        if (!(diff & mask)) { settle[i] = 0; continue; }
        if (++settle[i] < DEBOUNCE_TICKS) continue;
        settle[i] = 0;
        stable ^= mask;
        {
            edge_t e = { i, (stable & mask) ? 0x80 : 0x00, tick };
            e.flags |= ctrl.level;
            if (ring_put(&rx, e) < 0) errors++;
        }
    }
}

static u8 pack(u8 *buf)
{
    u8 n = 0;
    edge_t e;
    buf[n++] = 0x7E;
    buf[n++] = sequence++;
    n++;                               /* length, below */
    while (n + sizeof(edge_t) < sizeof wire - 3 && ring_get(&rx, &e)) {
        buf[n++] = rol8(e.id, 3);
        buf[n++] = e.flags;
        buf[n++] = HI8(e.stamp);
        buf[n++] = LO8(e.stamp);
    }
    buf[2] = n - 3;
    buf[n] = checksum8(buf, n);
    n++;
    {
        const u16 crc = crc16(buf, n);
        buf[n++] = crc >> 8;
        buf[n++] = crc;
    }
    return n;
}

static void ship(void)
{
    char hex[2 * sizeof wire + 1];
    const u8 len = pack(wire);
    u8 i;
    for (i = 0; i < len; i++) snprintf(&hex[i * 2], 3, "%02X", wire[i]);
    hal->log(hal, "%s", hex);
    if (crc16(wire, len) != 0) errors |= BIT(31);     /* the residue of a good frame is 0 */
}

static void isr_tick(void)
{
    tick += 211;                       /* wraps often, on purpose */
    if (++blink_div >= 25) { blink_div = 0; ctrl.level++; ctrl.trim -= 3; }
    temperature += (tick & 0x100) ? 3 : -2;
    debounce(hal->pad(hal, 0));
    if (ring_used(&rx) > RING_SIZE / 2 || TIMEOUT(tick, deadline)) {
        if (ring_used(&rx)) ship();
        deadline = tick + 9000;
        ctrl.count += 0x101;
        ctrl.mode++;
    }
    ctrl.enabled ^= 1;
}

static void overlay(void)
{
    char s[80];
    int bar;
    snprintf(s, sizeof s, "t=%04X q=%u e=%08lX ovr=%hu", tick, ring_used(&rx), (unsigned long)errors, rx.overruns);
    hal->draw_text(hal, 4, 8, s, 0x00FF00, 1);
    snprintf(s, sizeof s, "en%d m%d l%d trim%+d n%u T=%d", ctrl.enabled, ctrl.mode, ctrl.level, ctrl.trim, ctrl.count, temperature);
    hal->draw_text(hal, 4, 24, s, 0x00FF00, 1);
    bar = (temperature + 128) * 100 / 255;
    hal->fill(hal, 4, 36, bar, 4, temperature < 0 ? 0x4040FF : 0xFF4040, ctrl.enabled ? 255 : 128);
}

int MemoriesModInit(const MemoriesModHost *host, MemoriesMod *mod)
{
    hal = host;
    memset(&rx, 0, sizeof rx);
    memset(&ctrl, 0, sizeof ctrl);
    ctrl.trim = -7;
    deadline = tick + 500;
    mod->api = MEMORIES_MOD_API;
    mod->frame = isr_tick;
    mod->overlay = overlay;
    return 1;
}
