//# two_structs
int other(int a, int b);
typedef struct Item { s16 cost; u8 n; } Item; static Item items[2] = {{-7, 200}, {300, 3}};
static s32 t(s32 a, s32 b) { Item it = items[a & 1]; it.n += 100; it.cost += a & 7; items[1] = it; return it.cost / 2 * 100 + it.n + other(a, b); }
//@ other.c
typedef struct Item { int n; int cost; char name[4]; } Item; static Item items[2] = {{5, 70000, "ab"}, {-900, 7, "c"}};
int other(int a, int b) { Item it = items[b & 1]; it.n *= 1000; items[0] = it; return it.n / 3 + it.cost + it.name[1]; }
//@@
//# local_structs
static int one(int a) { struct S { int x; u8 y; } s = {a, 9}, k = s; k.y += 250; return k.x / 2 + k.y; }
static int two(int a) { struct S { s8 y; s16 x; } s = {.x = -5, .y = a}, k = s; k.x *= 3; return k.x * 100 + k.y; }
static int three(int a) { enum { X = 3 } e = X; typedef u8 T; T v = a; { enum { X = 4 }; typedef s8 T; T w = a; return v * X + w + e; } }
static s32 t(s32 a, s32 b) { return one(a) + two(b) + three(a); }
//# range_ptr_member
struct S { int v; int *at; struct S *up; }; static struct S r1 = {1}, r2 = {2, &r1.v, &r1};
static s32 t(s32 a, s32 b) { struct S *p = &r2; *p->at = a; p->up->v -= 3; p->up->at = &p->v; *r1.at = b; u8 k = r1.v; return r1.v / 4 + k + r2.v / 3; }
//# range_array_field
static struct { s16 q[4]; int n; } s; static void put(s16 *to, int v) { *to = v; } static void add(int v) { if (s.n < 4) s.q[s.n++] = v; }
static s32 t(s32 a, s32 b) { int i, r = 0; s.n = 0; add(a); add(-3); put(&s.q[2], b); put(s.q + 3, -9); for (i = 0; i < 4; i++) { u8 k = s.q[i]; r += s.q[i] / 2 + k; } return r; }
//# range_memcpy_fields
struct V { s16 x, y; }; struct W { struct V v[2]; int k; }; static struct W w;
static s32 t(s32 a, s32 b) { struct V in[2] = {{a, b}, {-9, 5}}; struct W c; memcpy(w.v, in, sizeof in); c = w; memmove(&c.v[0], &c.v[1], sizeof c.v[0]); u8 k = w.v[0].x; return c.v[0].x / 2 + w.v[0].y / 3 + k; }
//# range_text_digits
static s32 t(s32 a, s32 b) { char s[14]; int n = 0, i; u8 sum = 0; snprintf(s, sizeof s, "%d", a); for (i = 0; s[i]; i++) if (s[i] >= '0' && s[i] <= '9') { n = n * 10 + s[i] - '0'; sum = sum * 10 + (s[i] - '0'); } return n / 7 + sum; }
//# range_for_down
static s32 t(s32 a, s32 b) { int i, r = 0; s8 k; for (i = 3; i > -4; i -= 2) r = r * 5 + i / 2; for (k = 100; k > 0; k += 9) r++; for (i = a & 3; i; i--) r += i % 2; return r + i / 2; }
//# range_do_neg
static s32 t(s32 a, s32 b) { int x = a & 15; do { x -= 4; } while (x > 0); int y = x / 3; x = b & 15; while (1) { x -= 5; if (x < 0) break; } return y * 10 + x / 2 + (x >> 1); }
//# range_static_neg
static int hp = 10; static int hit(int n) { hp -= n; return hp; } 
static s32 t(s32 a, s32 b) { hp = 10; if (hp > 0) { hit(a & 31); return hp / 3 + hp % 3; } return hp; }
//# range_static_cond
static int hp; static s32 t(s32 a, s32 b) { hp = a & 15; if (hp > 0 && (hp -= b & 31) < 100) return hp / 3 * 10 + hp % 4; return 99; }
//# range_field_cond
struct M { int hp; }; static s32 t(s32 a, s32 b) { struct M m = {a & 15}, *p = &m; if (p->hp > 0 && (p->hp -= b & 31) < 100) return m.hp / 3 * 10 + p->hp % 4; return 99; }
//# range_param
static int third(int hp, int d) { if (hp > 0 && (hp -= d) <= 0) return hp / 3; return hp; } static s32 t(s32 a, s32 b) { return third(a & 15, b & 31); }
//# range_postfix
static s32 t(s32 a, s32 b) { int n = a & 3; if (n < 3 && n++ < 3) { return (3 - n - 1) / 2 + ((2 - n) >> 1) + (2 - n) / 2; } u8 k = b; if (k > 250 && ++k) return k; if (k < 5 && !k--) return k; return k * 2; }
//# range_comma
static s32 t(s32 a, s32 b) { int x = a & 7; while (x -= 3, x > 0) ; if ((x -= 1, x < 0)) return x / 2; return x; }
//# game_struct_local_array
static s32 t(s32 a, s32 b) { TestRecord v[2]; v[0] = gTest_aRecords[0]; v[1] = gTest_aRecords[1]; u8 k = v[1].d; return v[0].a / 2 + v[1].a / 2 + k; }
//# game_rect_copy
static s32 t(s32 a, s32 b) { struct { s16 x, y; } at; at.x = gTest_aRecords[2].at[1].x; TestRecord r = *gTest_pFirst; s32 i, n = 0; for (i = 0; i < 4; i++) n += r.list[i] * 40000; return n / 3 + at.x / 2 + (r.at[0].x << 16 >> 20); }
