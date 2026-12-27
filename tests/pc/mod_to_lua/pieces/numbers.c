/* Whole numbers of every width, and what C does to them. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <math.h>

#define MASK 0xFF00u
#define THIRD (1 << 3)
enum { SMALL = -3, BIG = 70000 };

static u32 hash;
static s16 kept = 5;

static s32 add(s32 a, s32 b) { return a + b; }
static s32 subtract(s32 a, s32 b) { return a - b; }
static s32 multiply(s32 a, s32 b) { return a * b; }
static s32 divide(s32 a, s32 b) { return b == 0 || b == -1 ? 0 : a / b; }
static s32 modulo(s32 a, s32 b) { return b == 0 || b == -1 ? 0 : a % b; }
static s32 divide_constants(s32 a, s32 b) { return a / 8 + b / -3 + (a & 0xFFF) / 7 + a % 8 - b % -5; }
static s32 shift_left(s32 a, s32 b) { return (a << (b & 31)) ^ (s32)((u32)b << (a & 7)); }
static s32 shift_right(s32 a, s32 b) { return (a >> (b & 31)) / 3 + (b >> 4); }
static s32 shift_unsigned(s32 a, s32 b) { return (s32)(((u32)a >> (b & 31)) + ((u32)b >> 28)); }
static s32 divide_unsigned(s32 a, s32 b) { return b ? (s32)((u32)a / (u32)b + (u32)a % (u32)b) : 1; }
static s32 compare_unsigned(s32 a, s32 b) { return ((u32)a < (u32)b) + 2 * ((u32)a >= 0x80000000u) + 4 * (a < b); }
static s32 compare_mixed(s32 a, s32 b) { u32 u = (u32)b; return (a < u) + 2 * (a == u) + 4 * (-1 > u); }
static s32 narrow_unsigned(s32 a, s32 b)
{
    u8 x = a;
    u16 y = b;
    x += b;
    y *= a;
    x -= 200;
    y <<= 3;
    return x * 65536 + y;
}
static s32 narrow_signed(s32 a, s32 b)
{
    s8 x = a;
    s16 y = b;
    x += b;
    y -= a;
    x *= 3;
    y /= 7;
    x >>= 1;
    return x * 65536 + y;
}
static s32 bits(s32 a, s32 b) { return (a & ~b) ^ (~a | (b & MASK)) ^ -b; }
static s32 bits_unsigned(s32 a, s32 b)
{
    u32 x = (u32)a, y = (u32)b;
    x &= ~y;
    y |= x ^ 0xF0F0F0F0u;
    return (s32)(~x - y);
}
static s32 long_product(s32 a, s32 b) { return (s32)(((s64)a * b) >> 16) + (s32)((s64)a * b / 1000); }
static s32 unsigned_long(s32 a, s32 b)
{
    u64 x = (u64)(s64)a * 0x9E3779B97F4A7C15ull, y = (u64)(u32)b + 1;
    return (s32)(x / y + x % y) + (x > y) * 3 + (s32)(x >> 60) + (s32)(y - x < x);
}
static s32 counting(s32 a, s32 b)
{
    int x = a & 15, y = b & 15, z[4] = {1, 2, 3, 4}, at = 0;
    z[at++] = x++ + 1;
    z[at++] += --y;
    z[at] = x-- - y++;
    if (x++ > 3 && y-- > 2) z[3] = x * y;
    return z[0] + z[1] * 100 + z[2] * 10000 + z[3] * 1000000 + x + y + at;
}
static s32 truth(s32 a, s32 b)
{
    int x = a > b, y = !a, z = (a && b) + (a || b);
    return x + 2 * y + 4 * z + 100 * ((a & 1) == (b < 0)) + (a ? b ? 7 : 8 : 9) + (!!b << 9);
}
static s32 commas(s32 a, s32 b)
{
    int x, y;
    x = (y = a ^ b, y + 1);
    x = y = x - (y >> 1);
    return x + y;
}
static s32 hashing(s32 a, s32 b)
{
    int i, h = 17;
    hash = 2166136261u;
    for (i = 0; i < 8; i++) {
        hash = (hash ^ (((u32)a >> (i * 4)) & 0xFF)) * 16777619u;
        h = h * 31 + ((b >> (i * 4)) & 0xFF);
    }
    return (s32)(hash / 3u) ^ h / 5;
}
static s32 small(s32 a, s32 b)
{
    const int x = a & 0xFF, y = (b & 0x3F) + 1;
    int left = x / y + x % y + (x * y >> 3);
    if (left < 40) left = 40;
    if (left > 900) left = 900;
    return (left - 40) / 3 - (x - 128) / 5 + (x - 128) % 5;
}
static s32 constants(s32 a, s32 b) { return a * THIRD + (b > BIG ? SMALL : BIG) + 'x' - '\n' + (s32)sizeof(TestRecord); }
static s32 statics(s32 a, s32 b)
{
    static u8 turns = 250;
    kept += (s16)a;
    turns++;
    return kept * turns + (b & 1);
}
static s32 fractions(s32 a, s32 b)
{
    double x = a / 16.0, y = (double)(b & 0xFFFF) + 0.5;
    float f = (float)(a & 0xFFFFF) * 0.1f;
    f += 1.25f;
    return (s32)(x / y) + (x < y) + (s32)(f * 3.0f) + (s32)sqrt((double)(b & 0xFFFF)) + (s32)(x > 0 ? 2.75 : -2.75) + (int)fabs(floor(-y));
}
static s32 unsigned_loop(s32 a, s32 b)
{
    unsigned i, n = 0;
    for (i = (unsigned)a & 7; i--;) n = n * 3 + i;
    return (s32)(n - (unsigned)(b & 3) - 5u);
}
static s32 chosen(s32 a, s32 b) { return MonsterEffects_AiBattleEdge(a, b, 3) + (a > 5 ? kept : hash) % 1000; }

s32 Pieces_Numbers(s32 which, s32 a, s32 b)
{
    s32 n = -1;
    switch (which) {
    case 0: n = add(a, b); break;
    case 1: n = subtract(a, b); break;
    case 2: n = multiply(a, b); break;
    case 3: n = divide(a, b); break;
    case 4: n = modulo(a, b); break;
    case 5: n = divide_constants(a, b); break;
    case 6: n = shift_left(a, b); break;
    case 7: n = shift_right(a, b); break;
    case 8: n = shift_unsigned(a, b); break;
    case 9: n = divide_unsigned(a, b); break;
    case 10: n = compare_unsigned(a, b); break;
    case 11: n = compare_mixed(a, b); break;
    case 12: n = narrow_unsigned(a, b); break;
    case 13: n = narrow_signed(a, b); break;
    case 14: n = bits(a, b); break;
    case 15: n = bits_unsigned(a, b); break;
    case 16: n = long_product(a, b); break;
    case 17: n = unsigned_long(a, b); break;
    case 18: n = counting(a, b); break;
    case 19: n = truth(a, b); break;
    case 20: n = commas(a, b); break;
    case 21: n = hashing(a, b); break;
    case 22: n = small(a, b); break;
    case 23: n = constants(a, b); break;
    case 24: n = statics(a, b); break;
    case 25: n = fractions(a, b); break;
    case 26: n = unsigned_loop(a, b); break;
    case 27: n = chosen(a, b); break;
    }
    return n / 2 + (n > 1000) * 7 + (n & 1); /* a number with too many bits shows in more than those it lacks */
}
