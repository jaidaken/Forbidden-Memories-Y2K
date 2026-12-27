/* The ways that C has through a function. */
#include "pieces.h"
#include "pc/mods/modapi.h"

static const MemoriesModHost *host;
static int limit = 6;

static int grow(void) { return ++limit; }

static s32 falling(s32 a, s32 b)
{
    int n = 0;
    switch (a & 7) {
    case 0:
        n = 1;
    case 1:
    case 2:
        n += 10;
        if (b & 1) break;
        n += 5;
        /* fall through */
    default:
        n += 100;
        break;
    case 5: {
        int more = b & 3;
        n = more * 7;
        break;
    }
    case 6:
        return -6;
    }
    return n;
}
static s32 choosing(s32 a, s32 b)
{
    int i, n = 0;
    for (i = 0; i < 6; i++) {
        switch ((a >> i) & 3) {
        case 0: continue;
        case 1: n += 1; break;
        case 2:
            if (b >> i & 1) break;
            n += 20;
            break;
        default: n += 300;
        }
        n += 4000;
    }
    return n;
}
static s32 leaving(s32 a, s32 b)
{
    int i, j, n = 0;
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 5; j++) {
            if (j == (a & 7)) break;
            if ((i + j) % 3 == (b & 3)) continue;
            n += i * j + 1;
        }
        if (n > 40) break;
        n += j * 100;
    }
    return n * 10 + i;
}
static s32 counting_down(s32 a, s32 b)
{
    int i, n = 0;
    for (i = a & 15; i > 0; i -= 3) n = n * 2 + i;
    for (i = 10; i >= (b & 7); i--) n += i;
    do {
        n -= 7;
        if (n < -50) break;
        if (n & 1) continue;
        n -= 2;
    } while (n > 100);
    return n + i;
}
static s32 moving_end(s32 a, s32 b)
{
    int i, n = 0, end = a & 7;
    for (i = 0; i < end; i++) {
        if (i == 2 && end < 12) end++;
        n += i;
    }
    for (i = 0; i < limit; i++) {
        if (limit < 9) grow();
        n += 10;
    }
    for (i = 0; i < 4; i++) {
        if (b & 1) i++;
        n += 1000;
    }
    limit = 6;
    return n;
}
static s32 jumping(s32 a, s32 b)
{
    int n = 0, i = a & 7;
again:
    n += i;
    if (i-- > 0 && n < 20) goto again;
    if (b & 1) goto out;
    n *= 2;
out:
    return n + i;
}
static s32 asking(s32 a, s32 b)
{
    int n = 0, x;
    while ((x = (a >> n) & 1) != 0 || n < (b & 3)) {
        n++;
        if (n > 30) break;
    }
    if (n > 2 && grow() > 7) n += 50;
    else if ((x = b & 7) > 3) n += x;
    else n--;
    limit = 6;
    return n;
}
static s32 settings(s32 a, s32 b) { return host->setting(host, "same", 12) + host->setting(host, "other", 3) + (a & b & 1); }
static s32 order(s32 a, s32 b)
{
    int n = a & 3, m[4] = {4, 5, 6, 7};
    limit = b & 7;
    n = limit + grow() * 10 + (n ? m[n] : grow());
    m[n & 3] = grow();
    n += limit * 100 + (grow() > 3 ? m[n & 3]++ : 7);
    n += m[0] + m[1] * 3 + m[2] * 5 + m[3] * 7;
    limit = 6;
    return n;
}

s32 Pieces_Control(s32 which, s32 a, s32 b)
{
    static s32 (*const pieces[])(s32, s32) = {falling, choosing, leaving, counting_down, moving_end, jumping, asking, settings, order};
    return which >= 0 && which < (s32)(sizeof pieces / sizeof pieces[0]) ? pieces[which](a, b) : -1;
}
void Pieces_ControlHost(const MemoriesModHost *from) { host = from; }
