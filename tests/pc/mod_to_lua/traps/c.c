//# refine_and
static s32 t(s32 a, s32 b) { int hp = a & 15; if (hp > 0 && (hp -= b & 31) < 100) return hp / 3 * 10 + hp % 4; return 99; }
//# refine_or
static s32 t(s32 a, s32 b) { int hp = a & 15; if (hp <= 0 || (hp -= b & 31) > 100) return 99; return (hp >> 1) + hp / 2 * 100; }
//# refine_while
static s32 t(s32 a, s32 b) { int n = a & 63, r = 0; while (n > 0 && (n -= 7) != 20) r += n / 2; return r; }
//# refine_u8
static s32 t(s32 a, s32 b) { u8 k = a, m = 0; if (k < 200 && (k += 100)) { m = k + 30; return m * 2 + (m > 255); } return b & 1; }
//# refine_index
static s32 t(s32 a, s32 b) { static const s8 v[5] = {1, -1, 2, -2, 0}; int n = a & 3, r = 0; if (n < 4 && v[n++] > 0) r = (4 - n) / 2 * 10 + (3 - n) / 2 + (3 - n) % 2; return r + b; }
//# refine_nested
static s32 t(s32 a, s32 b) { int x = a % 50; if (x >= 0) { if (x < 10 || (x = -x) < -20) return x / 7 + (x >> 2); return x % 8; } return 5; }
//# refine_ternary
static s32 t(s32 a, s32 b) { int x = a & 31; return x > 3 && (x -= 20) ? x / 3 : x; }
//# compound_array
static s32 t(s32 a, s32 b) { int i = (u32)a % 3; return (int[]){-7, 100001, 300}[i] / 2 + (u8)(int[]){-7, 100001, 300}[i] + (int[]){-7, 100001, 300}[i] % 4; }
//# compound_array_ptr
static int sum(const int *v, int n) { int r = 0; while (n--) r += v[n] / 2; return r; }
static s32 t(s32 a, s32 b) { const int *p = (const int[]){-7, 9, -3}; u8 k = p[(u32)a % 3]; return sum((int[]){-5, a & 7, -9}, 3) + k + p[1] / 2 + p[0] / 2; }
//# game_struct_copy
static s32 t(s32 a, s32 b) { TestRecord r = gTest_aRecords[a & 3]; u8 k = r.a; s8 m = r.d; return r.a / 3 + k + m + r.c / 2 + r.list[1] * r.list[2] + r.at[1].x / 5 + (s32)r.low; }
//# game_struct_assign
static TestRecord kept; static TestRecord *G32 *unused;
static s32 t(s32 a, s32 b) { kept = gTest_aRecords[a & 3]; (void)unused; return kept.a / 3 + (u8)kept.d + kept.c % 5 + (kept.a >> 2); }
//# game_array_copy
static s32 t(s32 a, s32 b) { s32 v[8]; int i, r = 0; memcpy(v, gTest_adwNumbers, sizeof v); for (i = 0; i < 8; i++) r += v[i] / 3 + (u8)v[i]; return r; }
//# game_rect
static s32 t(s32 a, s32 b) { struct { s16 x, y; } p; p.x = gTest_aRecords[1].at[0].x; p.y = gTest_aRecords[1].at[0].y; TestRect rc = {.x = p.x, .y = p.y}; return rc.x / 3 + rc.y % 7 + (u8)rc.x; }
//# toupper_range
static s32 t(s32 a, s32 b) { char c = a; if (c < 'a' || c > 'z') return -1; c = toupper(c); return (c - 'm') / 4 + (c - 'a') / 3 + (c - 90) % 4 + (u8)(c - 'a' + 32); }
//# toupper_const
static s32 t(s32 a, s32 b) { int c = toupper('q'); int d = tolower('Q'); return c * 1000 + d + (c == 'Q') + (c - 'q') / 5; }
//# atoi_big 64
static s32 t(s32 a, s32 b) { char s[16]; snprintf(s, sizeof s, "%u", (u32)a); int n = atoi(s) & 0x7FFFFFFF; return n / 2 + (b & 1); }
//# strtoul_hex
static s32 t(s32 a, s32 b) { char s[16], *e; snprintf(s, sizeof s, "%x;", a); u32 n = strtoul(s, &e, 16); return (s32)(n / 3) + *e; }
//# abs_uses
static s32 t(s32 a, s32 b) { s16 d = abs((s16)a - (s16)b); u8 k = abs(a % 1000); return d + k + abs(b / 2) % 100 + (int)labs(a / 4) / 3; }
//# strcmp_order
static s32 t(s32 a, s32 b) { char x[8], y[8]; snprintf(x, sizeof x, "%d", a % 1000); snprintf(y, sizeof y, "%d", b % 1000); int c = strcmp(x, y), d = strncmp(x, y, 2); return (c < 0) + (c > 0) * 2 + (d < 0) * 4 + (d > 0) * 8 + (strcmp("\xE9", "z") > 0) * 16; }
//# copy_overlap
static s32 t(s32 a, s32 b) { s16 v[6] = {1, 2, 3, 4, 5, 6}; char s[12] = "abcdefgh"; memmove(v + 1, v, 4 * sizeof *v); memmove(s, s + (a & 3), 5); s[8] = 0; LOG("%s", s); return v[0] + v[1] * 10 + v[2] * 100 + v[4] * 1000 + v[5] + (b & 1); }
//# text_return_mid
static const char *skip(const char *p, int n) { while (n-- > 0 && *p) p++; return p; }
static s32 t(s32 a, s32 b) { char s[24]; const char *p, *q; snprintf(s, sizeof s, "%dxyz", b); p = s + 1; q = skip(p, a & 3); return (int)(q - p) * 100 + (int)(q - s) + *q + (int)strlen(skip(q, 1)); }
//# text_return_literal
static const char *after(const char *p, char c) { const char *q = strchr(p, c); return q ? q + 1 : p; }
static s32 t(s32 a, s32 b) { static const char *const rows[2] = {"key=value", "plain"}; const char *v = after(rows[a & 1], '='); LOG("%s", v); return (int)strlen(v) + v[0] + (after("a:b", ':')[0]); }
//# text_max_min
static s32 t(s32 a, s32 b) { char s[40]; u32 u = a; s16 h = b; u8 c = b; int n = snprintf(s, sizeof s, "%u %hu %d %u %x", u, h, (s8)c, c * 1000000u * 100u, h); LOG("%s", s); return n; }
//# clamp_types
#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))
static s32 t(s32 a, s32 b) { u8 v = CLAMP(a, 0, 255); s16 w = CLAMP(b / 4, -300, 300u); u32 z = CLAMP(a, -5, 5); return v + w * 2 + (z > 100); }
//# time_wrap
static s32 t(s32 a, s32 b) { static u16 clock = 65000; static u32 ms; u16 then = clock; clock += 700; ms += 0x10000000u; return (u16)(clock - then) + (clock < then) * 10000 + (s32)(ms >> 28) + ((s16)(clock - then) > 0) + (ms - 1 > ms) * 7; }
//# rng_lcg
static u32 s = 12345; static u32 rnd(void) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } static int pick(int n) { return (int)(rnd() % n); } static float f01(void) { return (rnd() & 0xFFFFFF) / (float)0x1000000; }
static s32 t(s32 a, s32 b) { int v[8], i; for (i = 0; i < 8; i++) v[i] = i; for (i = 7; i > 0; i--) { int j = pick(i + 1), k = v[i]; v[i] = v[j]; v[j] = k; } return v[0] * 1000 + v[3] * 10 + (int)(f01() * 100) + (s32)(rnd() * 2654435761u >> 20); }
//# fnptr_table
typedef s16 (*Op)(u8, s8); static s16 o1(u8 a, s8 b) { return a + b; } static s16 o2(u8 a, s8 b) { return a * b * 9; } static const struct { const char *n; Op f; } ops[] = {{"add", o1}, {"mul", o2}, {0}};
static s32 t(s32 a, s32 b) { int i, r = 0; for (i = 0; ops[i].f; i++) r = r * 3 + ops[i].f(a, b) + ops[i].n[0]; return r; }
//# list_by_index
static struct { s8 next; u8 v; } n[8]; static s8 head;
static s32 t(s32 a, s32 b) { int i, r = 0; s8 *link; head = -1; for (i = 0; i < 8; i++) { n[i].v = a >> i * 3; link = &head; while (*link >= 0 && n[*link].v < n[i].v) link = &n[*link].next; n[i].next = *link; *link = i; } for (i = head; i >= 0; i = n[i].next) r = r * 3 + n[i].v; return r + (b & 1); }
//# int_ptr_field
struct S { int v, w; u8 k; }; static void add(int *p, int n) { *p += n; } static void half(u8 *p) { *p /= 2; *p += 200; }
static s32 t(s32 a, s32 b) { struct S s = {a & 15, b & 15, a}, *q = &s; add(&s.v, 5); add(&q->w, -30); half(&q->k); half(&s.k); return s.v * 100 + s.w / 4 + s.k; }
//# matrix
static s32 t(s32 a, s32 b) { s16 m[3][3] = {{4096, 0, 0}, {0, 4096}, {0, 0, 4096}}, r[3][3]; int i, j, k; m[0][1] = a; m[2][0] = b; for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) { s32 sum = 0; for (k = 0; k < 3; k++) sum += m[i][k] * m[k][j]; r[i][j] = sum >> 12; } return r[0][1] + r[2][1] * 3 + r[2][0]; }
//# va_text
static int say(int level, const char *f, ...) { char s[32]; va_list v; int n; va_start(v, f); n = vsnprintf(s, sizeof s, f, v); va_end(v); LOG("%d:%s", level, s); return n; }
static s32 t(s32 a, s32 b) { return say(1, "%d%%", a & 127) + say(b & 1, "%s-%05d", a & 1 ? "odd" : "even", b % 1000) + say(2, "plain"); }
//# const_text_table_nul
static const struct { char name[4]; char code[3]; u8 n; } rows[] = {{"abcd", "xy", 7}, {"q", {'a', 'b', 'c'}, 9}};
static s32 t(s32 a, s32 b) { int k = a & 1, i, r = 0; for (i = 0; i < 4; i++) r = r * 3 + rows[k].name[i]; for (i = 0; i < 3; i++) r += rows[k].code[i]; return r + rows[k].n + (int)sizeof rows; }
