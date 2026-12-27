/* A profile kept in a file of its own: a header, records, two copies in turn, CRC-32 over all of it. */
#include "types.h"
#include "pc/mods/modapi.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAGIC 0x464D5031u /* FMP1 */
#define VERSION 3
#define RECORDS 8

typedef struct { u32 magic; u16 version, count; u32 sequence; u32 crc; } Header;
typedef struct { u16 card; u8 level; s8 mood; s32 damage; char nick[8]; } Record;
typedef struct { Header header; Record records[RECORDS]; } Profile;

static const MemoriesModHost *host;
static Profile profile;
static u32 table[256];
static int dirty, delay = 100, loads, refused;
static u16 before;

static void make_table(void)
{
    u32 n, c;
    int k;
    for (n = 0; n < 256; n++) {
        for (c = n, k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ c >> 1 : c >> 1;
        table[n] = c;
    }
}
static u32 crc32(u32 crc, const u8 *data, size_t size)
{
    crc = ~crc;
    while (size--) crc = table[(crc ^ *data++) & 0xFF] ^ crc >> 8;
    return ~crc;
}

/* bytes in the file are little endian and packed, whatever the compiler does */
static u8 *put16(u8 *to, u16 value) { *to++ = value; *to++ = value >> 8; return to; }
static u8 *put32(u8 *to, u32 value) { to = put16(to, (u16)value); return put16(to, value >> 16); }
static u16 get16(const u8 **from) { u16 value = (*from)[0] | (*from)[1] << 8; *from += 2; return value; }
static u32 get32(const u8 **from) { u32 low = get16(from); return low | (u32)get16(from) << 16; }

static size_t pack(u8 *out)
{
    u8 *to = out;
    int i;
    to = put32(to, profile.header.magic);
    to = put16(to, profile.header.version);
    to = put16(to, profile.header.count);
    to = put32(to, profile.header.sequence);
    for (i = 0; i < profile.header.count; i++) {
        const Record *r = &profile.records[i];
        to = put16(to, r->card);
        *to++ = r->level;
        *to++ = (u8)r->mood;
        to = put32(to, (u32)r->damage);
        memcpy(to, r->nick, sizeof r->nick);
        to += sizeof r->nick;
    }
    to = put32(to, crc32(0, out, to - out));
    return to - out;
}

static int unpack(const u8 *in, size_t size, Profile *into)
{
    const u8 *from = in, *tail;
    int i;
    if (size < 16) return -1;
    tail = in + size - 4;
    if (get32(&tail) != crc32(0, in, size - 4)) return -2;
    memset(into, 0, sizeof *into);
    into->header.magic = get32(&from);
    if (into->header.magic != MAGIC) return -3;
    into->header.version = get16(&from);
    into->header.count = get16(&from);
    into->header.sequence = get32(&from);
    if (into->header.count > RECORDS || into->header.version > VERSION) return -4;
    for (i = 0; i < into->header.count; i++) {
        Record *r = into->records + i;
        r->card = get16(&from);
        r->level = *from++;
        r->mood = (s8)*from++;
        r->damage = (s32)get32(&from);
        memcpy(r->nick, from, sizeof r->nick), from += sizeof r->nick;
    }
    return i;
}

static const char *name_of(unsigned sequence) { return sequence & 1 ? "profile-b.sav" : "profile-a.sav"; }

static int save(void)
{
    static u8 bytes[sizeof(Profile) + 16];
    FILE *file;
    size_t size, written;
    profile.header.sequence++;
    size = pack(bytes);
    if (!(file = host->open_data(host, name_of(profile.header.sequence), "wb"))) return 0;
    written = fwrite(bytes, 1, size, file);
    if (profile.header.sequence % 5 == 0) { bytes[3] ^= 0x40; fclose(file); if (!(file = host->open_data(host, name_of(profile.header.sequence), "wb"))) return 0; written = fwrite(bytes, 1, size, file); } /* a torn write now and then */
    if (fclose(file) != 0 || written != size) return 0;
    return dirty = 0, 1;
}

static int load(void)
{
    static Profile copies[2];
    int i, best = -1;
    for (i = 0; i < 2; i++) {
        u8 bytes[256];
        FILE *file = host->open_data(host, name_of(i), "rb");
        size_t size;
        int found;
        if (!file) continue;
        fseek(file, 0, SEEK_END);
        size = ftell(file);
        fseek(file, 0, SEEK_SET);
        if (size > sizeof bytes) size = sizeof bytes;
        size = fread(bytes, 1, size, file);
        fclose(file);
        found = unpack(bytes, size, &copies[i]);
        if (found < 0) { refused++; host->log(host, "%s: refused, %d", name_of(i), found); continue; }
        if (best < 0 || (s32)(copies[i].header.sequence - copies[best].header.sequence) > 0) best = i;
    }
    if (best < 0) return 0;
    profile = copies[best];
    loads++;
    return 1;
}

static int by_damage(const void *a, const void *b)
{
    const Record *x = a, *y = b;
    if (x->damage != y->damage) return x->damage < y->damage ? 1 : -1;
    return x->card - y->card;
}

static void sort_records(void)
{
    int i, k;
    for (i = 1; i < profile.header.count; i++) for (k = i; k > 0 && by_damage(&profile.records[k - 1], &profile.records[k]) > 0; k--) {
        const Record moved = profile.records[k]; profile.records[k] = profile.records[k - 1]; profile.records[k - 1] = moved;
    }
}

static void on_damage(MemoriesModEvent *event)
{
    Record *r;
    if (event->phase != MEMORIES_AFTER) return;
    if (profile.header.count < RECORDS) r = &profile.records[profile.header.count++];
    else r = &profile.records[RECORDS - 1];
    if (profile.header.count == RECORDS && r->damage > event->b) return;
    r->card = event->b * 7 % 722 + 1;
    r->level = event->b / 100 * 13;
    r->mood = event->b - 1000;
    r->damage = event->a ? -event->b : event->b;
    snprintf(r->nick, sizeof r->nick, "%c%d", "KY"[event->a & 1], event->b);
    sort_records();
    dirty = 1;
}

static void frame(void)
{
    const u16 pad = host->pad(host, 0), down = pad & ~before;
    before = pad;
    if (dirty && --delay == 0) { delay = 100; if (!save()) host->log(host, "not saved"); }
    if (down & 0x4000) load();
    if (down & 0x2000 && profile.header.count) { profile.header.count /= 2; dirty = 1; }
}

static void overlay(void)
{
    char line[80];
    int i;
    snprintf(line, sizeof line, "#%lu v%hu %d loads %d refused %s", (unsigned long)profile.header.sequence, profile.header.version, loads, refused, dirty ? "*" : "");
    host->draw_text(host, 300, 10, line, 0xFFFFFF, 1);
    for (i = 0; i < profile.header.count; i++) {
        const Record *r = &profile.records[i];
        snprintf(line, sizeof line, "%-8.8s %03u L%u %+4d %6d", r->nick, r->card, r->level, r->mood, r->damage);
        host->draw_text(host, 300, 24 + i * 14, line, 0xFFFFFF, 1);
    }
}

int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    make_table();
    if (!load()) profile.header = (Header){ MAGIC, VERSION };
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->overlay = overlay;
    host->subscribe(host, MEMORIES_EVENT_DAMAGE, 0, on_damage);
    return 1;
}
