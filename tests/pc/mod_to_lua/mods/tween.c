/* Notices that slide in and out on curves: a table of easing functions, floats, a ring of notices. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
typedef float (*Ease)(float t);
static float linear(float t) { return t; }
static float quad_in(float t) { return t * t; }
static float quad_out(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
static float smooth(float t) { return t * t * (3.0f - 2.0f * t); }
static float bounce(float t)
{
    if (t < 1 / 2.75f) return 7.5625f * t * t;
    if (t < 2 / 2.75f) { t -= 1.5f / 2.75f; return 7.5625f * t * t + 0.75f; }
    t -= 2.25f / 2.75f;
    return 7.5625f * t * t + 0.9375f;
}
static const struct { const char *name; Ease in, out; } styles[] = {{"plain", linear, linear}, {"soft", quad_out, quad_in}, {"smooth", smooth, smooth}, {"bounce", bounce, quad_in}};
enum { STYLES = sizeof styles / sizeof styles[0], NOTICES = 4, IN = 20, STAY = 40, OUT = 15 };
typedef struct { char text[32]; int age; unsigned style; float from, to; } Notice;
static const MemoriesModHost *host;
static Notice ring[NOTICES];
static unsigned head;
static float wobble;

static float mix(float a, float b, float t) { return a + (b - a) * t; }
static float place(const Notice *n)
{
    if (n->age < IN) return mix(n->from, n->to, styles[n->style].in((float)n->age / IN));
    if (n->age < IN + STAY) return n->to + sinf(wobble) * 1.1f;
    return mix(n->to, n->from, styles[n->style].out((n->age - IN - STAY) / (float)OUT));
}
static int busy(const Notice *n) { return n->text[0] != '\0'; }
static void say(const char *text, unsigned style)
{
    Notice *n = &ring[head++ % NOTICES];
    *n = (Notice){.style = style % STYLES, .from = -120.0f, .to = 16.0f + 3.14159f * style};
    snprintf(n->text, sizeof n->text, "%s (%s)", text, styles[n->style].name);
}
static void damage(MemoriesModEvent *event)
{
    static const char *const who[] = {"You", "The CPU"};
    char text[24];
    if (event->phase == MEMORIES_BEFORE) return;
    snprintf(text, sizeof text, "%s: -%d", who[event->a & 1], event->b);
    say(text, event->b);
}
static void frame(void)
{
    int i;
    wobble += 0.1f;
    if (wobble > 6.2831853f) wobble -= 6.2831853f;
    for (i = 0; i < NOTICES; i++) {
        Notice *n = &ring[i];
        if (busy(n) && ++n->age >= IN + STAY + OUT) memset(n, 0, sizeof(Notice));
    }
}
static void overlay(void)
{
    int i;
    for (i = NOTICES; i-- > 0;) {
        const Notice *n = &ring[(head + i) % NOTICES];
        int x;
        if (!busy(n)) continue;
        x = (int)place(n);
        host->fill(host, x - 4, 40 + i * 22, host->text_width(host, n->text, 1) + 8, 18, 0x102030, (unsigned)(200 * quad_out(n->age < IN ? n->age / (float)IN : 1)));
        host->draw_text(host, x, 49 + i * 22, n->text, 0xFFFFFF, 1);
    }
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame, mod->overlay = overlay;
    say("Hello", 3);
    return host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, damage);
}
