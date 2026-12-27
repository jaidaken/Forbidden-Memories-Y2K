//# limit_whole_struct
typedef struct { int n, kind; } Level;
static const Level levels[3] = {{4, 1}, {2, 2}, {7, 3}};
static Level now = {5, 0};
static void load_level(Level *l, int k) { *l = levels[k % 3]; }
static int run(Level *l, int a) { int i, r = 0; for (i = 0; i < l->n; i++) { r += i * l->kind + 1; if (i == (a & 3)) load_level(l, a >> 2 & 3); } return r; }
static s32 t(s32 a, s32 b) { return run(&now, a) * 10 + (b & 1); }
//# limit_memcpy
typedef struct { int n, kind; } Level;
static const Level levels[3] = {{4, 1}, {2, 2}, {7, 3}};
static Level now = {5, 0};
static void load_level(Level *l, int k) { memcpy(l, &levels[k % 3], sizeof *l); }
static s32 t(s32 a, s32 b) { Level *l = &now; int i, r = 0; for (i = 0; i < l->n; i++) { r += i * l->kind + 1; if (i == (a & 3)) load_level(l, a >> 2 & 3); } return r * 10 + (b & 1); }
//# limit_memset
typedef struct { int n, kind; } Level;
static Level now[2] = {{5, 0}, {6, 1}};
static void clear(Level *l) { memset(l, 0, sizeof *l); }
static s32 t(s32 a, s32 b) { Level *l = &now[a & 1]; int i, r = 0; l[0] = (Level){6, 2}; for (i = 0; i < l->n; i++) { r += i; if (i == (b & 7)) clear(l); } return r; }
//# strncpy_prefix
static s32 t(s32 a, s32 b) { char s[16] = "hello world"; strncpy(s, "AB", 2); LOG("%s", s); return a & b; }
//# strncpy_cut_term
static char name[8];
static s32 t(s32 a, s32 b) { strcpy(name, "zzzzzz"); strncpy(name, a & 1 ? "abcdefgh" : "xy", 4); LOG("%s", name); return (int)strlen(name) + b; }
//# strchr_u8
static s32 t(s32 a, s32 b) { char s[8]; u8 c = a & 1 ? 0xE9 : 'b'; char *p; strcpy(s, "ab\xE9z"); p = strchr(s, c); return p ? (int)(p - s) : -1; }
//# abs_min
static s32 t(s32 a, s32 b) { s32 m = a & 1 ? (s32)0x80000000 : a; return abs(m) / 3 + (abs(m) < 0) + (b & 1); }
//# fwrite_fixed
static struct { char nick[8]; int n; } r;
static s32 t(s32 a, s32 b) { FILE *f = hh->open_data(hh, "notes.txt", "wb"); char in[24]; int n; if (!f) return 0; memset(&r, 0, sizeof r); snprintf(r.nick, sizeof r.nick, "%d", a & 255); fwrite(r.nick, 1, sizeof r.nick, f); fwrite("END", 1, 3, f); fclose(f);
  f = hh->open_data(hh, "notes.txt", "rb"); n = (int)fread(in, 1, sizeof in, f); fclose(f); return n * 100 + in[8] + (b & 1); }
//# fwrite_nul
static s32 t(s32 a, s32 b) { FILE *f = hh->open_data(hh, "notes.txt", "w"); char in[24]; int n; if (!f) return 0; n = snprintf(in, sizeof in, "%d", a & 255); fwrite(in, 1, n + 1, f); n = (int)fwrite("ab", 1, 3, f); fclose(f);
  f = hh->open_data(hh, "notes.txt", "r"); n = n * 100 + (int)fread(in, 1, sizeof in, f); fclose(f); return n + (b & 1); }
//# struct_param_global
struct S { int x, y; }; static struct S g; static int f(struct S s) { g.x = 9; return s.x * 2 + s.y; } static int h(const struct S *s) { g.y++; return s->y; }
static int k(struct S s) { h(&g); g = (struct S){1, 2}; return s.x + s.y; }
static s32 t(s32 a, s32 b) { g.x = a & 63; g.y = b & 63; int r = f(g); r = r * 10 + h(&g); g.x = a & 7; return r * 100 + k(g); }
//# struct_const_copy
struct S { int x, y; }; static struct S g; static void bump(void) { g.x++; }
static s32 t(s32 a, s32 b) { g.x = a & 63; g.y = b & 63; const struct S old = g; bump(); if (old.x != g.x) return old.x * 100 + g.x; return -1; }
//# macro_double
#define RATE 0.1
#define SCALE (1.0f / 3)
#define BIG 3000000000
#define HALF 1/2
static s32 t(s32 a, s32 b) { float f = RATE; double d = RATE; float g = a & 255; f *= RATE; g = g * RATE + SCALE; return (s32)(f * 1e9f) + (s32)(d * 1e9) + (s32)(g * 1000) + (BIG > b) + 3 * HALF; }
//# macro_same_name
#define SIZE 4
static int one(int x) { int size = x; return size * SIZE; }
#undef SIZE
#define SIZE 9
static int two(int x) { return x * SIZE; }
static s32 t(s32 a, s32 b) { return one(a & 15) * 1000 + two(b & 15); }
//# macro_neg
#define LOW -5
#define SUM 2 + 3
static s32 t(s32 a, s32 b) { return (a & 7) - LOW * 2 - SUM * 2 - -LOW; }
//# unsigned_sub_cmp
static s32 t(s32 a, s32 b) { u32 now = a, then = b; u16 n = a, m = b; int r = 0; if (now - then < 100) r++; if ((u16)(n - m) < 100) r += 2; if (n - m < 100) r += 4; if ((s32)(now - then) > 0) r += 8; if (strlen("abc") - 5 > 0) r += 16; for (size_t i = 3; i < 4; i--) r += 32; return r; }
//# signed_mod_index
static s32 t(s32 a, s32 b) { static const char *const w[3] = {"x", "yy", "zzz"}; int i = a % 3; if (i < 0) i += 3; return (int)strlen(w[i]) * 10 + (b >> 31) + (a / -7) + (a % -7) + b / 65536 * 4096; }
//# bool_type
static s32 t(s32 a, s32 b) { bool p = a & 4, q = b; bool r = !p; r |= q; p ^= 1; r += 2; char c = p; q = 0.4f; return p + q * 2 + r * 4 + c * 8 + (p == true) * 16; }
//# nested_ternary
static s32 t(s32 a, s32 b) { const char *s = a > 0 ? b > 0 ? "pp" : b < 0 ? "pn" : NULL : "n"; int z = a > b ? 0 : a & 1; return (s ? (int)strlen(s) : 7) * 10 + z + (a ? 0 : 5); }
//# ptr_null_ternary
struct S { int v; struct S *next; }; static struct S x = {3}, y = {4, &x};
static s32 t(s32 a, s32 b) { struct S *p = a & 1 ? &y : NULL, *q = p ? p->next : &x; const struct S *r = b & 1 ? NULL : q; int n = 0; for (; q; q = q->next) n += q->v; return n * 10 + (r ? r->v : 9) + !p; }
//# fallthrough_default_first
static s32 t(s32 a, s32 b) { int r = 0, i; for (i = 0; i < 4; i++) switch ((a >> i * 2) & 3) { default: r += 100; case 0: r += 1; case 1: r += 10; break; case 2: if (b & 1) continue; r = -r; } return r; }
//# duff ! CaseStmt
static s32 t(s32 a, s32 b) { int n = (a & 7) + 1, r = 0, k = (n + 3) / 4; switch (n % 4) { case 0: do { r++; case 3: r++; case 2: r++; case 1: r++; } while (--k > 0); } return r + b; }
//# static_init_once
static int next(void) { static int n = 5; static u8 k = 250; n += 2; return n + ++k; }
static s32 t(s32 a, s32 b) { int r = next(); if (a & 1) r = r * 2 + next(); return r & 0xFFFFF; }
//# local_arrays_loop
static s32 t(s32 a, s32 b) { int r = 0; for (int i = 0; i < 3; i++) { int v[3] = {i, a & 7}; char s[4] = ""; v[2]++; v[0] += v[2]; s[0] = 'a' + i; r = r * 7 + v[0] + v[1] + v[2] + s[0] + s[1]; } return r + b; }
//# shadow_param_mod
static int f(int n) { while (n > 9) n /= 10; return n; } static u8 g(u8 n) { n *= 2; return n; } static s16 h(int n) { return n; } static int w(s8 x, u16 y) { return x + y; }
static s32 t(s32 a, s32 b) { return f(a) * 1000 + g(a) + h(b) + w(a, b) + f(g(300)); }
//# s64_math
static s32 t(s32 a, s32 b) { s64 x = (s64)a * b; u64 y = (u64)a * 3; x += 0x7FFFFFFF; x >>= 5; y /= 7; y >>= 3; s64 z = x / (b | 1); return (s32)x ^ (s32)(y % 1000003) ^ (s32)z ^ (s32)(x % 1000) + (y > (u64)x) + (s32)(x * 31 >> 32); }
//# s64_float
static s32 t(s32 a, s32 b) { s64 x = (s64)a * b; float f = x; double d = x; u32 u = b; f += u; d -= a; return (s32)(f / 1e12f) + (s32)(d / 1e10) + (f == d) + (s32)((float)a == a) * 2; }
//# hex_float_text
static s32 t(s32 a, s32 b) { char s[48]; int n = snprintf(s, sizeof s, "%.3f %5.1f%% %g", (a & 1023) / 7.0, (b & 1023) / 3.0f, 0.1f); LOG("%s|%+.2e|%G", s, a / 3.0, 1e-7); return n; }
//# text_table_2d
static char rows[3][8]; static const char abc[] = "abcdef";
static s32 t(s32 a, s32 b) { int i, r = 0; for (i = 0; i < 3; i++) { strcpy(rows[i], abc + ((a >> i) & 3)); rows[i][2 + i] = '\0'; } strcat(rows[0], rows[1]); for (i = 0; i < 3; i++) r = r * 31 + (int)strlen(rows[i]) + rows[i][1]; LOG("%s %s %s", rows[0], rows[1], &rows[2][1]); return r; }
//# text_edit 64
static s32 t(s32 a, s32 b) { char s[20], *p, *q; snprintf(s, sizeof s, "%d", a); for (p = s, q = s + strlen(s) - 1; p < q; p++, q--) { char c = *p; *p = *q; *q = c; } if ((p = strchr(s, '-'))) *p = 0; q = s; while (*q == '0') q++; LOG("%s,%s", s, q); return atoi(q) ^ b; }
//# strtok_like
static char *word(char **from) { char *p = *from, *start; while (*p == ' ') p++; if (!*p) return NULL; start = p; while (*p && *p != ' ') p++; if (*p) *p++ = 0; *from = p; return start; }
static s32 t(s32 a, s32 b) { char s[32], *at = s, *w; int n = 0; snprintf(s, sizeof s, " %d  %d x %s", a, b, a & 1 ? "yes " : ""); while ((w = word(&at)) != NULL) { n = n * 5 + (int)strlen(w) + w[0]; } return n; }
//# text_param_out
static int make(char *out, int size, const char *a, int n) { int k = snprintf(out, size, "%s:%d", a, n); if (k >= size) out[size - 2] = '~'; return k; }
static s32 t(s32 a, s32 b) { char s[8]; int k = make(s, sizeof s, a & 1 ? "ab" : "abcd", b); LOG("[%s]", s); return k; }
//# enum_array
enum { RED, GREEN, BLUE, N_ }; static const int cost[N_] = {[BLUE] = 7, [RED] = 1}; static const char *const nm[] = {[GREEN] = "green", [BLUE] = "blue"};
static s32 t(s32 a, s32 b) { int k = (u32)a % N_; return cost[k] * 100 + (nm[k] ? nm[k][0] : 0) + (int)(sizeof nm / sizeof *nm) + b % 5; }
