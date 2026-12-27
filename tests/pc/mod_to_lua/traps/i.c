//# typedef_copied
typedef struct { s16 cost; int n; struct { u8 a; s8 b; } in; } Item;
extern Item shared[3];
s32 fill_items(s32 a);
//@ other.c
typedef struct { s16 cost; int n; struct { u8 a; s8 b; } in; } Item;
Item shared[3];
s32 fill_items(s32 a) { int i; for (i = 0; i < 3; i++) shared[i].cost = (s16)(a * i), shared[i].n = -a - i, shared[i].in.b = (s8)a, shared[i].in.a = (u8)(a + 200); return shared[1].n; }
//@@
static s32 t(s32 a, s32 b) { s32 n = fill_items(a); Item one = shared[b & 1]; return n + one.cost / 3 + one.n / 7 + one.in.a * 2 + one.in.b / 2 + shared[2].cost; }
//# tag_copied_in_order
struct Inner { int v; }; struct Outer { struct Inner *to; s16 n; };
extern struct Outer outer; s32 other_way(s32 a);
//@ other.c
struct Outer { struct Inner *to; s16 n; }; struct Inner { int v; };
struct Outer outer; static struct Inner inner;
s32 other_way(s32 a) { outer.to = &inner; outer.n = (s16)a; inner.v = a >> 3; return outer.n / 5; }
//@@
static s32 t(s32 a, s32 b) { s32 n = other_way(a) + other_way(b); return n + outer.to->v / 9 + outer.n; }
//# only_named_here
struct Hidden; struct Hidden *hidden_get(s32 a); s32 hidden_sum(const struct Hidden *h);
//@ other.c
struct Hidden { u8 k; int n; }; static struct Hidden all[4];
struct Hidden *hidden_get(s32 a) { all[a & 3].n -= a; all[a & 3].k += 77; return &all[a & 3]; }
s32 hidden_sum(const struct Hidden *h) { return h->n / 3 + h->k; }
//@@
static s32 t(s32 a, s32 b) { struct Hidden *h = hidden_get(a); return hidden_sum(h) + hidden_sum(hidden_get(b)); }
//# shadowed_in_blocks
struct S { int n; s16 k, only_here; };
static s32 t(s32 a, s32 b)
{
    struct S s = {a, 3, (s16)(b >> 2)}; s32 sum = 0;
    { struct S { s8 k; u8 n; int z; } s2 = {(s8)a, (u8)b, -a}; sum += s2.k / 3 + s2.n + s2.z / 7; { typedef struct S T; T t2 = s2; sum -= t2.n; } }
    { struct S again = s; again.k = (s16)b; sum += again.n / 5 + again.k / 5 + again.only_here; }
    for (int i = 0; i < 2; i++) { enum { STEP = 5 }; struct S { int n[2]; } r = {{a >> 5, i}}; sum += r.n[i] / STEP; }
    { enum { STEP = -7 }; sum += b / STEP; }
    return sum + s.n / 2;
}
//# enums_two_files
enum Kind { NONE, SOME = 5 }; s32 kind_of(s32 a);
static s32 t(s32 a, s32 b) { enum Kind k = (enum Kind)(a & 7); return (k > NONE) + SOME + kind_of(b); }
//@ other.c
enum Kind { BELOW = -3, ABOVE = 9 };
s32 kind_of(s32 a) { enum Kind k = a & 1 ? BELOW : ABOVE; return k / 2 + (k < 0) * 10; }
//@@
//# text_lent
static u32 hash(const char *text) { const u8 *p = (const u8 *)text; u32 h = 5381; while (*p) h = h * 33 ^ *p++; return h; }
static s32 t(s32 a, s32 b) { static const char *const names[] = {"one", "two\xE9", "three"}; char s[90]; u32 n; snprintf(s, sizeof s, "%d/%s/%d", a, names[(u32)b % 3], b); n = hash(s); return (s32)(n + hash(names[(u32)a % 3]) * 3 + hash("fixed") + (hash(s) == n)); }
//# text_lent_long
static u32 hash(const char *text) { const u8 *p = (const u8 *)text; u32 h = 1; while (*p) h = h * 31 + *p++; return h; }
static s32 t(s32 a, s32 b) { char s[300]; s32 i; s[0] = 0; for (i = 0; i < (a & 15); i++) snprintf(s + strlen(s), sizeof s - strlen(s), "%d,", b + i); return (s32)(hash(s) + strlen(s)); }
//# strncat_forms
static s32 t(s32 a, s32 b) { char s[60] = "ab", w[40]; s32 n = 0; u32 i; strncat(s, "cdefgh", a & 7); snprintf(w, sizeof w, "%d", b); strncat(s, w, 3); strncat(s, w, 30); for (i = 0; s[i]; i++) n = n * 7 + s[i]; return n; }
//# popcounts
static s32 t(s32 a, s32 b) { u8 m = (u8)a; return __builtin_popcount(a) * 100 + __builtin_popcount((u32)b) * 10000 + __builtin_popcount(m) + __builtin_popcountll((u64)(s64)a) * 7; }
//# compound_texts
static const char *pick(int i) { return ((const char *const[]){"one", "two", "three", "four"})[i & 3]; }
static s32 t(s32 a, s32 b) { const char *const *all = (const char *const[]){"x", "yy", "zzz"}; const char *p = pick(a); s32 n = 0; while (*p) n = n * 5 + *p++; return n + (s32)strlen(all[(u32)b % 3]) + strcmp((const char *const[]){"a", "b"}[b & 1], "b"); }
//# write_forms
#define INIT if (0) return 0
static s32 total(const char *name) { u8 all[256]; s32 n, i, sum = 0; FILE *f = hh->open_data(hh, name, "rb"); if (!f) return -1; n = (s32)fread(all, 1, sizeof all, f); fclose(f); for (i = 0; i < n; i++) sum = sum * 17 + all[i]; return sum + n * 1000; }
struct Head { char name[8]; u16 marks[3]; };
static s32 t(s32 a, s32 b)
{
    struct Head h; char s[24]; u8 raw[5]; s16 half[2]; s32 n, i; FILE *f;
    memset(&h, 0, sizeof h), snprintf(h.name, sizeof h.name, "%d", a), h.marks[1] = (u16)b, h.marks[2] = (u16)a;
    for (i = 0; i < 5; i++) raw[i] = (u8)(a >> i);
    half[0] = (s16)a, half[1] = (s16)b;
    f = hh->open_data(hh, "w.bin", "wb");
    if (!f) return 0;
    fwrite(h.name, 1, sizeof h.name, f), fwrite(h.marks, sizeof h.marks[0], 3, f), fwrite(raw, 1, (u32)b % 6, f), fwrite(half, 2, 2, f), fwrite(half, 1, 2, f);
    n = snprintf(s, sizeof s, "n=%d", b);
    n += (s32)fwrite(s, 1, n, f), fwrite("end", 1, 3, f), fwrite("end", 1, 4, f), fwrite(s, 1, strlen(s), f), n += (s32)fwrite(raw + 1, 2, 2, f);
    fclose(f);
    return total("w.bin") + n;
}
//# held_by_and
static s32 t(s32 a, s32 b) { s32 x = a & 31, y = b & 31, n = 0; if (x > 3 && (y -= 40) < 0) n = x / 3 + y / 3; while (y < 30 && (y += 9) != 3) n -= y / 2; return n * 100 + (x > 9 && x < 20 ? x / 2 : (x -= 25) / 2); }
//# rounded_floats
static s32 t(s32 a, s32 b) { char s[60]; snprintf(s, sizeof s, "%.1f %.1f %.0f %.2f", floor(a / 7.0), ceil(b / 1e6), (double)floorf(-0.0f), ceil(-0.25)); return (s32)strlen(s) + s[0] + s[4] * 3 + s[7]; }
//# copy_text_rows
struct Roll { char names[3][12]; const char *words[2]; s16 marks[2][2]; };
static struct Roll kept_roll;
static s32 t(s32 a, s32 b)
{
    struct Roll r, other; s32 i, n = 0;
    memset(&r, 0, sizeof r);
    for (i = 0; i < 3; i++) snprintf(r.names[i], sizeof r.names[i], "%d.%d", i, a & 0xFFFF);
    r.words[0] = b & 1 ? "odd" : "even", r.words[1] = "last", r.marks[1][0] = (s16)b;
    other = r; kept_roll = other; snprintf(r.names[1], 5, "x%d", b & 63); other.marks[1][0]++;
    for (i = 0; i < 3; i++) n = n * 7 + (s32)strlen(kept_roll.names[i]) + kept_roll.names[i][0] + (s32)strlen(r.names[i]);
    return n + (s32)strlen(kept_roll.words[0]) * 1000 + kept_roll.marks[1][0] / 3 + other.marks[1][0];
}
//# pointer_differences
static s32 t(s32 a, s32 b) { static s16 v[40]; s16 *p = v + (a & 31), *q = &v[b & 31]; size_t n = p - v; int d = (int)(p - q); return d / 3 + (d < (int)(sizeof v / sizeof *v)) + (s32)n + (p > q); }
//# same_names_two_files
struct Item { s16 cost; int n; };
static struct Item mine = {3, -5}; s32 other_item(s32 a);
static s32 t(s32 a, s32 b) { mine.cost = (s16)a, mine.n = b; return other_item(a) + mine.cost / 3 + mine.n / 5; }
//@ other.c
struct Item { u8 cost; s16 n; };
static struct Item his = {200, 7};
s32 other_item(s32 a) { his.cost += (u8)a, his.n -= (s16)a; return his.cost * 3 + his.n / 7; }
//@@
//# enum_in_struct
static struct Lamp { int n; enum Light { DARK = -3, DIM, BRIGHT = 40 } light; struct { enum { LEFT, RIGHT } side; } at; } lamp = {1, BRIGHT, {RIGHT}};
static s32 t(s32 a, s32 b)
{
    struct { enum { OFF, ON } state; } s = {a & 1 ? ON : OFF}; enum Light old = lamp.light;
    lamp.light = a > b ? DARK : b & 1 ? DIM : BRIGHT; if (s.state == ON) lamp.at.side = lamp.at.side == LEFT ? RIGHT : LEFT;
    return old / 2 + (lamp.light < 0) * 10 + lamp.at.side * 100 + s.state;
}
