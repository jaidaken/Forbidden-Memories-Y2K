/* Dialogs from a small byte code: say, ask, jump, call, set; typed out letter by letter. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdio.h>
#include <string.h>
enum { END, SAY, ASK, JUMP, IF, ADD, CALL, RETURN, WAIT };
#define W(n) (u8)((n) & 0xFF), (u8)((n) >> 8)
static const MemoriesModHost *host;
static const char *const texts[] = {"Welcome to the shop.", "Buy a card?", "You have %d cards now.", "Come back soon!", "Too many cards...", ""};
static const u8 program[] = {
    /*  0 */ SAY, 0, ASK, 1, IF, 1, W(13), SAY, 3, JUMP, W(27),
    /* 13 */ CALL, W(20), SAY, 2, JUMP, W(2),
    /* 20 */ ADD, 1, WAIT, 9, RETURN, 0, 0,
    /* 27 */ WAIT, 30, IF, 6, W(2), SAY, 4, ADD, (u8)-6, JUMP, W(0), END,
};
typedef struct { u16 at, stack[4]; u8 depth, waiting; s8 answer; const char *text; int letters; } Machine;
static Machine machine;
static int cards;
static u16 last;

static u16 word(const u8 **from) { u16 value = (*from)[0] | (*from)[1] << 8; *from += 2; return value; }
static int step(Machine *m)
{
    const u8 *code = program + m->at;
    u8 op = *code++;
    u16 target;
    switch (op) {
    case SAY: case ASK:
        m->text = texts[*code++];
        m->letters = 0;
        m->answer = op == ASK ? 0 : -1;
        break;
    case IF: {
        u8 least = *code++;
        target = word(&code);
        if (least == 1 ? m->answer > 0 : cards >= least) break;
        code = program + target;
        break;
    }
    case CALL:
        target = word(&code);
        if (m->depth == sizeof m->stack / sizeof m->stack[0]) goto broken;
        m->stack[m->depth++] = (u16)(code - program);
        code = program + target;
        break;
    case RETURN:
        if (!m->depth) goto broken;
        code = &program[m->stack[--m->depth]];
        break;
    case ADD: cards += (s8)*code++; break;
    case WAIT: m->waiting = *code++; break;
    case JUMP: code = program + word(&code); break;
    case END: memset(m, 0, sizeof *m); return 0;
    default: goto broken;
    }
    m->at = (u16)(code - program);
    return op != SAY && op != ASK && op != WAIT;
broken:
    host->log(host, "dialog: %u at %u", op, m->at);
    memset(m, 0, sizeof *m);
    return 0;
}
static void frame(void)
{
    u16 pad = host->pad(host, 0), new_ = pad & ~last;
    last = pad;
    if (machine.waiting) { machine.waiting--; return; }
    if (machine.text) {
        if (machine.text[machine.letters]) { machine.letters += pad & 0x40 ? 2 : 1; if (machine.letters > (int)strlen(machine.text)) machine.letters = strlen(machine.text); return; }
        if (!(new_ & 0x60)) return;
        if (!machine.answer) machine.answer = new_ & 0x40 ? 1 : 2;
        if (machine.answer == 2) machine.answer = -2;
        machine.text = NULL;
    }
    while (step(&machine)) {}
}
static void overlay(void)
{
    char whole[64], part[64];
    if (!machine.text) return;
    if (machine.text == texts[2]) snprintf(whole, sizeof whole, "You have %d cards now.", cards);
    else strcpy(whole, machine.text);
    strncpy(part, whole, sizeof part - 1);
    part[machine.letters < 63 ? machine.letters : 63] = 0;
    host->draw_text(host, 30, 200, part, 0xFFFFFF, 1);
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API, mod->frame = frame, mod->overlay = overlay;
    return 1;
}
