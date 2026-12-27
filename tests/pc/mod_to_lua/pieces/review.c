/* Pieces that an independent review found to come out wrong with nothing said, one for each finding, and their neighbours. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const MemoriesModHost *host;
enum { RED, GREEN, BLUE, COLORS };
enum Low { LOWEST = -3, MIDDLE = 4 };

/* --- initialisers with holes */
typedef struct { s16 n[4]; const char *name; struct { u8 x, y; } at; } Holed;
static s32 holes(s32 a, s32 b)
{
    static const s32 one[4] = {[2] = 5}, two[6] = {[1] = 4, 5};
    static const s16 price[COLORS] = {[GREEN] = 10, [BLUE] = 20};
    static const Holed many[3] = {[1] = {.n = {[3] = 7}, .at.y = 9}, [2] = {.name = "last", .n = {1, [2] = 3}}};
    static const char *const names[4] = {[1] = "one", [3] = "three"};
    static const s8 table[3][3] = {[1] = {[1] = 6}, [2][0] = 8};
    s32 local[5] = {[3] = a, [1] = b};
    const Holed made = {.at = {.y = (u8)a}, .n[1] = (s16)b};
    const int i = a & 3, j = b & 3;
    return one[i] + two[(b & 7) % 6] * 10 + price[i % 3] * 100 + many[i % 3].n[j] * 7 + many[i % 3].at.y + (names[j] ? (s32)strlen(names[j]) : 50) +
        table[i % 3][j % 3] * 1000 + local[(a & 7) % 5] / 3 + made.at.y + made.n[j] + made.at.x + (many[i % 3].name != NULL);
}
/* --- fields of bits of the mod's own */
typedef struct { u8 kind : 2, n : 6; } Packed;
static s32 bit_fields(s32 a, s32 b)
{
    struct { u8 hp : 4; s32 n : 4; u32 rest : 20; } s = {15, 7, 3};
    Packed c = {a, b}, d;
    s.hp++;
    s.n++;
    s.rest -= 5 + (a & 7);
    d = c;
    d.n += a;
    d.kind = d.kind * 3 + 1;
    c.n <<= 1;
    return s.hp + s.n * 100 + (s32)(s.rest >> 3) + c.kind * 10 + c.n * 1000 + d.kind + d.n * 7 + (d.kind = a >> 3);
}
/* --- the order of side effects */
#define MAX(a, b) ((a) > (b) ? (a) : (b))
static s32 sequence(s32 a, s32 b)
{
    s32 i = a & 7, j = b & 7, k = 3, m, r = i++ > 3 ? i : -1, q = j++ && j == 4;
    s32 t = (k++, k * 2);
    m = MAX(i++, j++);
    r += i-- == 5 || i == 6;
    return m * 1000 + i * 100 + j * 10 + r + q * 5 + t * 7 + k;
}
/* --- macros that do something */
#define NEXT (n++)
#define ZAP (g_zapped = 7)
#define SEVEN (3 + 4)
static s32 g_zapped;
static s32 macros(s32 a, s32 b)
{
    s32 n = 5, r = NEXT, q = 0;
    g_zapped = a & 3;
    if (ZAP) q++;
    return r * 100 + n + g_zapped * 1000 + q + SEVEN + (b & 1);
}
/* --- structures by value */
typedef struct { s32 x, y; s32 k[3]; Packed bits; } Whole;
static Whole g_whole;
static void set(s32 *p) { *p = 77; }
static s32 by_pointer(Whole s) { s32 *q = s.k; q[0] = 1; return s.k[0] + s.x; }
static s32 by_memset(Whole s) { memset(s.k, 0, sizeof s.k); return s.k[1]; }
static s32 by_field(Whole s) { s32 *p = &s.x; *p = 4; return s.x; }
static s32 meanwhile(Whole s) { set(&g_whole.x); g_whole.k[1]++; return s.x + s.k[1]; }
static Whole given_back(Whole s) { return s; }
static s32 values(s32 a, s32 b)
{
    Whole t = {a, b, {b, a, 9}}, u;
    s32 n = by_pointer(t) + by_memset(t) + by_field(t);
    g_whole = t;
    n += meanwhile(g_whole) * 3;
    u = given_back(t);
    u.k[2]++;
    return n + t.k[0] * 5 + t.k[1] + t.x * 7 + t.k[2] + g_whole.x + u.k[2] * 11;
}
/* --- two views of the same bytes */
static s32 signs(s32 a, s32 b)
{
    u8 px[2] = {(u8)a, 200}, y[2];
    const s8 *d = (const s8 *)px;
    s8 x[2] = {(s8)b, -5};
    s32 word[1] = {a};
    u32 *u = (u32 *)word;
    static const u8 text[] = "\xff\x80z";
    char s[4] = "a\x90";
    const u8 *p = (const u8 *)"abc";
    memcpy(y, x, 2);
    return d[0] + d[1] * 3 + y[0] * 7 + y[1] + (*u / 2 > 100) * 100000 + text[b & 1] + s[1] + p[a & 3] * 11;
}
static void blank(void *to, int n) { while (n--) ((u8 *)to)[n] = 200; }
static s32 any_view(s32 a, s32 b)
{
    s8 x[3] = {1, 2, 3};
    blank(x, 1 + (a & 1));
    return x[0] + x[1] * 10 + x[2] * 100 + (b & 1);
}
/* --- do ... while and what its test sees */
static s32 scopes(s32 a, s32 b)
{
    s32 left = 3, turns = 0, x = 0, n = 0, i;
    do { s32 left = 0; turns++; n += left; } while (--left > 0);
    do { s32 x = a & 15; n += x; } while (++n < 30 && x < 5);
    for (i = 0; i < 4; i++) { s32 i = 9; n += i; if (b & 1) continue; n++; }
    return turns * 100 + n + x;
}
/* --- the right side first */
static s32 g_life, g_list[4];
static s32 burn(void) { g_life -= 100; gTest_adwNumbers[1]++; return 50; }
static s32 place(void) { g_list[0]++; return g_list[0] & 3; }
static s32 right_first(s32 a, s32 b)
{
    s32 v[4] = {0};
    g_life = 1000 + (a & 0xFFF);
    g_life -= burn();
    g_list[0] = b & 3;
    v[place()] = place() + 5;
    v[place()] += place() * 10;
    gTest_adwNumbers[1] += burn();
    g_life = g_life + burn();
    return g_life + v[0] + v[1] * 3 + v[2] * 5 + v[3] * 7 + gTest_adwNumbers[1] % 1000;
}
/* --- arrays of rows */
static s32 rows(s32 a, s32 b)
{
    s32 m[3][2] = {{a, b}, {3, 4}, {5, 6}}, n[3][2], *q = m[0], i, sum = 0;
    memcpy(n, m, sizeof m);
    n[0][1]++;
    memmove(&m[0], &m[1], 2 * sizeof m[0]);
    for (i = 0; i < 6; i++) sum = sum * 3 + n[i / 2][i % 2] + m[i / 2][i % 2];
    for (i = 0; i < 6; i++) q[i] = i + 1;
    return sum + m[1][1] * 7 + m[2][0];
}
/* --- compound assignment with an unsigned or small type */
static s32 compounds(s32 a, s32 b)
{
    s32 x = a, y = a, w = a;
    s16 z = (s16)a;
    float f = (float)(b & 0xFFF);
    u32 n = (b & 63) + 1;
    x /= n;
    y %= sizeof(s32);
    z /= 7u;
    w *= 1.5;
    f += a & 0xFF;
    f -= 0.1;
    return x / 3 + y / 5 + z + ((a & 0xFFFFF) == a ? w : 0) + (s32)(f * 10.0f);
}
/* --- bool */
static s32 bools(s32 a, s32 b)
{
    bool q = false, on = 1, many = 1, back = 1;
    q |= b;
    on++;
    many += 1;
    back -= (a & 1);
    back--;
    return q + on * 10 + many * 100 + back * 1000 + (bool)a * 10000 + (q == true) + sizeof(bool);
}
/* --- ++ at the end of 32 bits */
static s32 g_far;
static s32 ends(s32 a, s32 b)
{
    s32 x = 0x7FFFFFFF, y = a;
    g_far = -0x7FFFFFFF - 1;
    x++;
    y++;
    g_far--;
    return (x < 0) + 2 * (y < a) + 4 * (g_far > 0) + (b & 1) * 8;
}
/* --- what printf makes of its arguments */
static s32 printed(s32 a, s32 b)
{
    char s[64];
    const u32 n = (u32)a;
    host->log(host, "%d %u %hd %hhd %hu %hhu %x %hx", n, a, a, a, a, a, b, b);
    host->log(host, "%5d|%-5d|%05d|%+d|% d|%.3d|%lld", b, b, b & 0xFF, b, b, b & 0xF, (long long)a * b);
    snprintf(s, 0, "%d", 12);
    strcpy(s, "old");
    snprintf(s, a & 3, "%d%c", b, 'x');
    host->log(host, "%s", s);
    return snprintf(s, sizeof s, "%d %s%c%s", n, "a", a & 1 ? 0 : 'b', "c") * 100 + (s32)strlen(s);
}
/* --- names that the tool could take for its own */
static s32 h(s32 a, s32 b, s32 c) { return a + 3 * b + 5 * c; }
static s32 deck_size(void) { return 40; }
struct deck { s32 a, b; };
static struct deck copy_deck(struct deck d) { d.a++; return d; }
static struct deck new_deck(void) { struct deck d = {7, 8}; return d; }
static s32 deck(void) { static s32 size; return ++size % 100 + deck_size(); }
static s32 g_named;
static s32 names(s32 a, s32 b)
{
    s32 value1 = 9, v[2] = {1, a}, value2 = 5, start = 2, fenced = 3, place = 4, last1 = 6;
    struct deck one = copy_deck(new_deck()), two = one;
    two.a += b & 7;
    return h(v[0], (g_named = 5, 2), value1) + v[1]++ % 9 + value2 + one.a + two.a + start + fenced + place + last1 + deck() % 40 + g_named;
}
/* --- the small ones */
static const char *nm(s32 k) { return k & 1 ? "odd" : NULL; }
static s32 small_ones(s32 a, s32 b)
{
    const char *s = nm(a);
    char word[8] = "xyz";
    const s64 x = (s64)a * 0x100000000ll + b;
    const float zero = (b & 0) * 1.0f, nan = zero / zero;
    enum Low low = a & 1 ? LOWEST : MIDDLE;
    s32 out = (s32)(x >> 63) + 'WXYZ' + ('\xff' < 0) * 1000 + !(nan < 1) * 5 + !(nan >= 1) * 9 + (nan != nan) * 11;
    out += (s ? s[0] : -1) + (word[5] == 0) * 13 + word[b & 7] + (low < 0) * 17 + low;
    return out;
}
static s32 fields_over(s32 a, s32 b)
{
    struct { s32 a, b, c; } s = {a, b, 3}, t = {0, 0, 0};
    s32 *p = &t.a;
    memcpy(&t.b, &s.a, 8);
    p[0] = 6;
    return t.a + t.b / 2 + t.c / 3;
}
static struct deck g_later;
static struct deck *g_to_later = &g_later;
static struct deck g_later = {5, 6};
static s32 later(s32 a, s32 b) { g_to_later->b = b & 15; return g_later.a + g_later.b + (a & 1); }
static s32 unnamed_bits(s32 a, s32 b)
{
    struct { u8 x : 3; u8 : 2; u8 y : 3; } s = {5, 6};
    union { s32 whole; u8 part[4]; } u = {.part = {1, 2, (u8)a}};
    s.y += b;
    return s.x + s.y * 10 + u.whole % 10007;
}
static s32 limits_told(s32 a, s32 b) { return (s32)host->limit(host, "nonsense") + (host->limit(host, "attack") > 0) + (a & b & 1); }
/* What random_c.py found. */
static struct Unit { s32 hp; s8 low : 4; } g_units[3];
static s32 g_low = 3;
static struct { s32 a; u8 b[2]; } g_found;
static s32 first_of(s32 *at, s32 n) { return at[n]; }
static s32 field_of_it(const void *from) { return ((const u8 *)from)[4]; }
static struct Late { s32 n[2]; } g_late;
static s32 late_sum(struct Late one, s32 x, struct Late two) { one.n[0] += x; two.n[1]++; return one.n[0] * 3 + one.n[1] + two.n[1] * 7; }
static s32 late_change(s32 x) { g_late.n[1] += x; return x + g_late.n[0]++ % 50; }
static s32 (*const g_late_too)(struct Late, s32, struct Late) = late_sum;
/* clang copies a structure that is an argument after it has worked out the other arguments. */
static u32 next_to(const u32 *at) { return *at + 9u > 0xFFFFFFF0u ? 1 : (*at + 0x90000000u) >> 4; }
static s32 through_its_address(u32 given) { return (s32)next_to(&given); }
static s32 given_late(s32 a, s32 b)
{
    s32 out = late_change(a & 3) > (u64)g_late.n[1] / 2;
    out += ((u64)g_late.n[1] <= (u64)(s64)late_change(-(b & 3))) * 5;
    out += through_its_address((u32)a) % 1000;
    g_late.n[0] &= 0xFFFF;
    g_late.n[1] = b & 0xFF;
    out += late_sum(g_late, late_change(a & 7), g_late);
    return out + g_late_too(g_late, late_sum(g_late, late_change(b & 3), g_late), g_late) % 1000;
}
static s32 by_chance(s32 a, s32 b)
{
    char rows[2][5] = {"x", "four"}, words[2][3] = {[1] = "ab"};
    bool flags[4] = {[1] = 1}, one = 1;
    struct { s8 text[3]; s32 last; } now = {{1, 2, 3}, 4}, later = {{(s8)a, (s8)b, 5}, a};
    s8 *in = now.text;
    s32 *end = &now.last;
    struct { s64 wide; float part; u8 end; } odd = {(s64)a * b, (b & 0xFFF) * 0.25f, 3};
    s32 *low = &g_low, out;
    const s64 near = (a & 7) - 3;
    g_low = -(a & 0xFFFF);
    out = (*low >> 4) + first_of(low, 0);
    out += ((u8 *)rows)[a & 7] * 3 + rows[0][4];
    memset(rows, 'z', sizeof rows);
    out += words[1][b & 1];
    memset(words, 0, sizeof words);
    out += words[1][0] * 19;
    flags[a & 3] |= 10;
    flags[2]--;
    now = later;
    out += in[b & 1] * 29 + *end * 31;
    one += a & 1 ? -1u : 0u;
    const u32 whole = (g_units[0].low = 10 + (a & 1) * 8) + 1 - 5;
    out += (whole > 100) * 41;
    out += (s32)(gTest_aRecords[2].middle = (u32)b) * 37 + (s32)(gTest_aRecords[b & 1].low = (u32)a);
    out += one * 23;
    out += ((u8 *)flags)[2] * 5 + ((u8 *)flags)[b & 3] * 7;
    out += (s32)((u64)(b & 0xFF) % -7) + (near < 1.5f) * 11 + (near > -2.5) * 13;
    g_found.b[0] = (u8)b;
    out += field_of_it(&g_found);
    memset(&g_found, 0, sizeof g_found);
    out += g_found.b[0] * 17;
    odd.wide ^= 5;
    odd.part += 0.5f;
    return out + ((u8 *)&odd)[b & 15] + (s32)odd.wide + (s32)(odd.part * 4);
}
/* The second review: calls that stand by themselves, places that a function gives, floats as they are, texts by pointers, goto. */
static s32 g_calls;
static void up(void) { g_calls += 3; }
static void down(void) { g_calls -= 1; }
static u8 tell_calls(s32 x) { g_calls = g_calls * 5 + x; return (u8)x; }
static s32 next_of(s32 i) { g_calls++; return i + 1; }
static void (*const by_side[])(void) = {up, down};
static const struct Row { const char *key; void (*act)(s32); struct { void (*in)(void); void (*run[2])(void); } state; } g_rows[] = {
    {"a", NULL, {up, {down, up}}}, {"b", (void (*)(s32))tell_calls, {down, {up, down}}}, {0}};
static s32 calls_alone(s32 a, s32 b)
{
    const struct Row *r;
    s32 i;
    g_calls = 0;
    by_side[a & 1]();
    for (r = g_rows; r->key; r++) if (r->act) r->act(b & 7);
    g_rows[b & 1].state.in();
    g_rows[a & 1].state.run[b & 1]();
    r = g_rows, r++;
    r->state.in();
    for (i = 0; i < 3; i = next_of(i), by_side[0]()) if (i == (a & 3)) by_side[1]();
    (u8)tell_calls(2);
    (void)(u8)tell_calls(4);
    a & 1 ? up() : down();
    return g_calls;
}
static s32 g_at;
static struct Unit *unit_now(void) { return &g_units[++g_at % 3]; }
static s32 *place_now(void) { g_at++; return &g_units[g_at % 3].hp; }
static s32 places_given(s32 a, s32 b)
{
    s32 x = a & 0xFFFFFFF;
    memset(g_units, 0, sizeof g_units), g_at = 0;
    unit_now()->hp += 5, unit_now()->hp++;
    *place_now() += b & 0xFFFF;
    *place_now() += g_at * 9;
    place_now()[0] = g_at + unit_now()->hp;
    unit_now()->hp = g_at;
    --*place_now();
    unit_now()->low -= 3;
    x *= 1.1f;
    return g_units[0].hp + g_units[1].hp * 3 + g_units[2].hp * 7 + g_units[g_at % 3].low + g_at * 100 + (s32)((b & 0xFFFFFFF) * 0.1f) + (s32)((a & 0xFFFF) * 3.14159f) + x;
}
static s32 add_word(const char **table, s32 count, const char *word) { table[count++] = word; return count; }
static s32 rows_sum(char rows[][8], s32 count) { s32 sum = 0; while (count--) sum += atoi(rows[count]); return sum; }
static s32 texts_by_pointers(s32 a, s32 b)
{
    const char *words[4] = {"aa", "bb"}, **p = words + (a & 1), *found = NULL;
    char rows[3][8] = {"12", "7"}, *argv[3];
    s32 count = add_word(words, 2, b & 1 ? "zz" : "c"), i = 0, r = 0, v[3] = {a & 7, 3, 9};
    snprintf(rows[2], sizeof rows[2], "%d", b % 1000);
    argv[0] = rows[0], argv[1] = rows[a & 1], argv[2] = rows[2] + 1;
    if (b & 2) goto done;
    r = v[i++];
    found = strrchr(rows[0], '2');
again:
    r += v[i++] + atoi(argv[1]) * !strcmp(argv[0], "12");
    if (i < 3) goto again;
done:
    host->log(host, "%s %s %s", p[1], words[count - 1], argv[2]);
    return r * 1000 + rows_sum(rows, 3) + (found ? (s32)(found - rows[0]) : -1);
}
/* A function called from inside its own replacement: the replacement again. */
static s32 (*was)(s32, s32, s32, s32);
static s32 (*const pieces[])(s32, s32) = {holes, bit_fields, sequence, macros, values, signs, any_view, scopes, right_first, rows, compounds, bools, ends, printed, names,
                                          small_ones, fields_over, later, unnamed_bits, limits_told, by_chance, given_late, calls_alone, places_given, texts_by_pointers};
static s32 mine(s32 which, s32 a, s32 b, s32 depth)
{
    if (which == 100) return depth < 3 ? SD_PitchFromNote(100, a, b, depth + 1) + 1 : was(which, a, b, depth);
    return which >= 0 && which < (s32)(sizeof pieces / sizeof pieces[0]) ? pieces[which](a, b) : -1;
}
int Pieces_Review(const MemoriesModHost *from)
{
    host = from;
    return host->hook(host, (void *)SD_PitchFromNote, (void *)mine, (void **)&was);
}
