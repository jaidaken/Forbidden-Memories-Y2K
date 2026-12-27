//# game_struct_min
static s32 t(s32 a, s32 b) { TestRecord r = gTest_aRecords[1]; return r.a / 2; }
//# game_struct_s16
static s32 t(s32 a, s32 b) { TestRecord r = gTest_aRecords[1]; s8 x = r.a; return x; }
//# game_struct_param
static int f(TestRecord r) { return r.a / 2 + (u8)r.d; }
static s32 t(s32 a, s32 b) { return f(gTest_aRecords[a & 3]); }
//# game_struct_memcpy
static s32 t(s32 a, s32 b) { TestRecord r; memcpy(&r, &gTest_aRecords[a & 3], sizeof r); return r.a / 2 + (u8)r.d; }
//# game_struct_through
static TestRecord best; static void look(const TestRecord *r) { if (r->a > best.a) best = *r; }
static s32 t(s32 a, s32 b) { int i; best.a = -32768; for (i = 0; i < RECORDS; i++) look(&gTest_aRecords[i]); return best.d / 3 + (s16)best.d + best.c / 2; }
//# game_struct_list
static TestRecord mine[RECORDS]; static int by(const void *x, const void *y) { return ((const TestRecord *)x)->a - ((const TestRecord *)y)->a; }
static s32 t(s32 a, s32 b) { int i, r = 0; for (i = 0; i < RECORDS; i++) mine[i] = gTest_aRecords[i]; qsort(mine, RECORDS, sizeof mine[0], by); for (i = 0; i < RECORDS; i++) r = r * 3 + mine[i].a / 7 + (u8)mine[i].d; return r; }
//# game_pointer_walk
static s32 t(s32 a, s32 b) { TestRecord *r = gTest_pFirst; int n = 0; for (; r; r = r->next) { n += r->a / 3 + (r->low << 3) + (u8)r->d; r->b += 7; if (r->c < 0) r->c = -r->c; } return n; }
//# compound_min
static s32 t(s32 a, s32 b) { return (const int[]){-7, 8}[a & 1] / 2; }
//# compound_arg
static int total(const s16 *v, int n) { int i, r = 0; for (i = 0; i < n; i++) r += v[i] * 1000 / 7; return r; }
static s32 t(s32 a, s32 b) { return total((const s16[]){-100, 200, -300}, 3) + total((s16[2]){a, b}, 2); }
//# compound_text
static s32 t(s32 a, s32 b) { const char *const *n = (const char *const[]){"one", "two", "three"}; return (int)strlen(n[(u32)a % 3]) + n[1][0]; }
//# struct_array_return
struct B { s8 v[4]; int n; }; static struct B make(int a) { struct B b = {{1, 2, 3, a}, a & 3}; return b; } static struct B pass(struct B b) { b.v[0]++; return b; }
static s32 t(s32 a, s32 b) { struct B x = make(a), y = pass(x); x.v[1] = 9; y = pass(pass(y)); return x.v[0] + y.v[0] * 10 + y.v[1] * 100 + y.v[3] / 3 + make(b).v[3] / 5; }
//# strchr_int
static s32 t(s32 a, s32 b) { char s[8] = "a\xC3\xA9z"; char *p = strchr(s, 0xC3), *q = strrchr(s, 0xA9); return (p ? (int)(p - s) : -1) * 10 + (q ? (int)(q - s) : -1); }
//# memchr_like ! memchr
static s32 t(s32 a, s32 b) { u8 v[6] = {200, 1, 255, 3, 0, 7}; const u8 *p = memchr(v, 255, 6); return p ? (int)(p - v) : -1; }
//# long_text
static s32 t(s32 a, s32 b) { static const char help[] = "First line, with words and more words and so on, until it is quite long, longer than any line of the script may be, and more and more, or less\nsecond line, and, or\nthird line\nfourth line, which is long as well, and has a \"quoted, and escaped\" part, or two of them, to see what comes of it, and more\n"; LOG("%s", help); return (int)sizeof help + a; }
//# text_no_indent
static s32 t(s32 a, s32 b) { LOG("a\nb\nc\nd\n"); LOG("a\n b\n c"); LOG("\n\n\n x"); LOG("1\n\t2\n\t3\n\t4"); return a; }
//# narrow_arg_order
static int k; static int nx(void) { return ++k; } static int three(int x, int y, int z) { return x * 100 + y * 10 + z; }
static s32 t(s32 a, s32 b) { k = a & 1; int v[4] = {nx(), nx(), nx()}; struct { int p, q; } s = {.q = nx(), .p = nx()}; return three(nx() % 7, k % 7, nx() % 7) * 1000 + v[0] + v[2] * 3 + s.p * 10 + s.q; }
//# float_neg_zero
static s32 t(s32 a, s32 b) { float f = -(float)(a & 1); double d = floor(-0.5 * (b & 1)), e = fmod(-7.5, 2), r = ceil(-0.5); LOG("%.1f %.1f %.1f %.1f %.1f", f, d, e, r, -f * 0); return (s32)(f * 10) + (1 / (r - 1) < 0); }
//# float_types
static s32 t(s32 a, s32 b) { float x = 16777217, y = a / 3.0f; double z = a / 3.0; float w = 0.1f + 0.2f; int n = 3.99f; u8 c = 200 + 50.7; s16 q = -1.5 * 100; x += 1; return (y == z) + (x == 16777216.0f) * 2 + (w == 0.3f) * 4 + n * 10 + c + q + (s32)(0.1f * 10 == 1.0f) * 1000; }
//# float_ftoa
static s32 t(s32 a, s32 b) { float v[3] = {a * 0.001f, (float)b, 1e10f}; float m = v[0] > v[1] ? v[0] : v[1]; m = m < 0 ? -m : m; LOG("%d %d %.2f %.0f", (int)m, (int)(m * 10) % 10, m / 3, v[2]); return (int)(m / 1000); }
//# array_of_struct_ptr
struct I { const char *n; int c; }; static struct I items[4] = {{"a", 1}, {"b", 2}, {"c", 3}, {"d", 4}}; static struct I *bag[4]; static int nb;
static s32 t(s32 a, s32 b) { int i, r = 0; nb = 0; for (i = 0; i < 4; i++) if (a >> i & 1) bag[nb++] = &items[i]; if (nb > 1) { struct I *x = bag[0]; bag[0] = bag[nb - 1]; bag[nb - 1] = x; } for (i = 0; i < nb; i++) { bag[i]->c++; r = r * 5 + bag[i]->c % 50 + bag[i]->n[0]; } if (nb && bag[0] == &items[2]) r++; items[0] = items[3]; return r + items[0].c % 9 + (nb ? (int)(bag[0] - items) : 0); }
//# ptr_diff_struct
struct I { int c; s16 d; }; static struct I v[8];
static struct I *find(int c) { struct I *p; for (p = v; p < v + 8; p++) if (p->c == c) return p; return NULL; }
static s32 t(s32 a, s32 b) { int i; struct I *p; for (i = 0; i < 8; i++) v[i].c = i * i; p = find((a & 7) * (a & 7)); p->d = b; p[p == v + 7 ? 0 : 1].d++; return (int)(p - v) * 10 + p->d / 2 + (p >= &v[4]); }
//# double_ptr
static int x1 = 1, x2 = 2; static void choose(int **p, int w) { *p = w ? &x1 : &x2; } static void out3(int *a, int *b, s16 *c) { *a = 5; *b = *a + 1; if (c) *c = 70000; }
static s32 t(s32 a, s32 b) { int *p, q, r[2]; s16 c = 0; choose(&p, a & 1); *p += b & 3; out3(&q, &r[1], &c); out3(&r[0], &q, NULL); return *p % 100 + q * 10 + r[0] + r[1] + c; }
//# alias_params
static void mix(int *a, int *b) { *a += 1; *b *= 2; *a += *b; } static void sw(int *a, int *b) { int k = *a; *a = *b; *b = k; }
static s32 t(s32 a, s32 b) { int x = a & 31, v[3] = {b & 7, 2, 3}; mix(&x, &x); mix(&v[0], &v[0]); sw(&v[1], &v[2]); sw(v, v + 1); return x * 1000 + v[0] * 100 + v[1] * 10 + v[2]; }
//# macros_side
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define SQ(x) x * x
static s32 t(s32 a, s32 b) { int i = a & 7, j = b & 7, m = MAX(i++, j++), n = SQ(i + 1); return m * 1000 + n * 10 + i + j; }
//# ends_in_while
static s32 t(s32 a, s32 b) { int n = 0, m = a & 15; while (n < 100) { if (m-- == 0) break; n += 3; if (n % 2) continue; do { n++; if (n > 50) goto done; } while (n % 5); } done: return n * 100 + m; }
