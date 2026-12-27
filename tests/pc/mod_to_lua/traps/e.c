//# two_files
extern int total; extern const s16 table[4]; int half(int n); extern struct P { s16 x; u8 y; } spot; void push(int n);
static s32 t(s32 a, s32 b) { push(a); push(-b / 2); spot.x = a; spot.y += 200; return total / 2 + half(b) + table[a & 3] / 3 + spot.x / 5 + spot.y; }
//@ other.c
int total = 5; const s16 table[4] = {-7, 32767, -32768, 1}; struct P { s16 x; u8 y; }; struct P spot = {-3, 7};
static int kept; int half(int n) { kept = n; return n / 2 - kept % 3; }
void push(int n) { total += n; total %= 100000; }
//@@
//# two_files_static
int next_a(void); int next_b(int); extern u8 level;
static int count = 3; static int helper(int x) { return x + count++; }
static s32 t(s32 a, s32 b) { level = a; return next_a() * 100 + next_b(level + 250) + helper(b & 7) % 1000; }
//@ one.c
static int count = -9; u8 level = 250; static int helper(int x) { return x - count--; } int next_a(void) { level += 10; return helper(level) % 100; }
//@ two.c
extern u8 level; static u8 count; static u8 helper(int x) { return x + count++; } int next_b(int n) { return helper(n) + level / 2; }
//@@
//# strcmp_forms
static s32 t(s32 a, s32 b) { char x[8], y[8]; int r = 0; snprintf(x, sizeof x, "%d", a & 3); snprintf(y, sizeof y, "%d", b & 3); if (strcmp(x, y)) r++; if (!strcmp(x, y)) r += 2; if (strcmp(x, y) == 0 && x[0] != '0') r += 4; r += (strcmp(x, y) != 0) * 8; r += strcmp(x, y) ? 16 : 32; switch (!!strcmp(x, y)) { case 0: r += 64; } while (strcmp(x, "3") < 0) { x[0]++; r += 128; } if (strcmp(x, y) > 0 || memcmp(x, y, 2)) r += 1024; return r; }
//# ctype_forms
static s32 t(s32 a, s32 b) { int c = a & 127, r = 0; r += (isalpha(c) != 0) + !!isdigit(c) * 2; if (!isspace(c) && (isupper(c) || c == '_')) r += 4; r += isxdigit(c) ? 8 : 0; if (ispunct(c)) r += 16; c = toupper(c) + tolower(c); return r * 1000 + c; }
//# loop_cond_effects
static int k; static int more(void) { return k++ < 5; }
static s32 t(s32 a, s32 b) { int r = 0, i = 9; k = a & 3; while (more() && --i) r += i; do r++; while (more()); for (; i-- && r < 40; r += 2) if (i == 3) continue; else r++; if (k++ > 5 ? --i : ++i) r += i; return r * 100 + k * 10 + i; }
//# state_of_switch_var
static s32 t(s32 a, s32 b) { static int st; int r = 0; for (int i = 0; i < 5; i++) switch (st) { case 0: st = a & 1 ? 2 : 1; r += 1; break; case 1: r += 10; st++; /* fall through */ case 2: r += 100; st = b & 1 ? 0 : 3; break; default: st = 0; r += 1000; } return r; }
//# array_param_write
static void fill(int v[], int n) { for (int i = 0; i < n; i++) v[i] = i * n; } static void rows(int m[][3], int n) { while (n-- > 0) fill(m[n], 3); } static int edge(int (*m)[3]) { return m[1][2] + (*m)[1] + *m[0]; }
static s32 t(s32 a, s32 b) { int m[2][3], v[6]; fill(v, 6); rows(m, 2); fill(v + 2, a & 3); m[0][0] = v[3]; return edge(m) * 100 + v[2] + v[4] + v[5]; }
//# struct_nested_alias
struct In { int v[2]; }; struct Out { struct In in[2]; struct In one; }; static struct Out o;
static struct In *pick(int i) { return i & 1 ? &o.one : &o.in[i >> 1 & 1]; }
static s32 t(s32 a, s32 b) { struct In keep = o.one, *p = pick(a), *q = pick(b); p->v[0] = a & 15; q->v[0] += 3; o.one = *p; *q = keep; q->v[1]++; o.in[1] = o.in[0]; o.in[0].v[0] = 1; return o.in[1].v[0] * 1000 + o.one.v[0] * 100 + o.in[0].v[1] % 50 + keep.v[0] % 7 + (p == q); }
//# u16_time
static s32 t(s32 a, s32 b) { u16 x = a, y = b; s16 d = x - y; int up = d > 0, e = (s16)(x + 0x8000) < 0; u8 lo = x, hi = x >> 8; u16 z = lo << 8 | hi; z ^= 0xA5A5; return up + e * 2 + z + (u8)(lo - hi) * 3 + (s8)(lo * 3); }
//# bits_in_struct_array
static struct { u8 on : 1, kind : 3, n : 4; s8 dir : 2; } c[4];
static s32 t(s32 a, s32 b) { int i, r = 0; for (i = 0; i < 4; i++) { c[i].on ^= a >> i; c[i].kind += b & 3; c[i].n -= 1; c[i].dir = i; r = r * 5 + c[i].on + c[i].kind * 2 + c[i].n + c[i].dir; if (c[i].n-- == 3) c[i].kind = 9; } return r; }
//# time_text
static s32 t(s32 a, s32 b) { u32 f = (u32)a % 1000000; char s[24]; int n = snprintf(s, sizeof s, "%02u:%02u.%02u", f / 3600, f / 60 % 60, f % 60 * 100 / 60); LOG("%s %-6.2f%%|%3d%%", s, (b & 255) * 100.0 / 256, (b & 255) * 100 / 255); return n; }
//# number_commas
static s32 t(s32 a, s32 b) { char d[16], o[24]; int n, i, k = 0; n = snprintf(d, sizeof d, "%u", (u32)a); for (i = 0; i < n; i++) { o[k++] = d[i]; if ((n - i - 1) % 3 == 0 && i != n - 1) o[k++] = ','; } o[k] = 0; LOG("%s", o); return k; }
//# itoa_back
static char *text_of(int v) { static char s[14]; char *p = s + sizeof s - 1; unsigned u = v < 0 ? -(unsigned)v : v; *p = 0; do *--p = '0' + u % 10; while (u /= 10); if (v < 0) *--p = '-'; return p; }
static s32 t(s32 a, s32 b) { LOG("%s", text_of(a)); LOG("[%s]", text_of(b)); return (int)strlen(text_of(a)) + text_of(b)[0]; }
//# macro_loop_table
#define ROW(n, v) {#n, v, sizeof #n - 1},
static const struct { const char *n; int v; size_t len; } rows[] = { ROW(alpha, -3) ROW(be, 0x10) ROW(c, 'c') };
static s32 t(s32 a, s32 b) { size_t i; int r = 0; for (i = 0; i < sizeof rows / sizeof rows[0]; ++i) r = r * 7 + rows[i].v / 2 + (int)rows[i].len; for (i = sizeof rows / sizeof rows[0]; i-- > 0;) r += rows[i].n[0]; return r + a % 3; }
//# param_reuse
static int gcd(int a, int b) { while (b) { int r = a % b; a = b; b = r; } return a; } static u32 powm(u32 b, u32 e, u32 m) { u32 r = 1; for (b %= m; e; e >>= 1, b = b * b % m) if (e & 1) r = r * b % m; return r; }
static s32 t(s32 a, s32 b) { return gcd(a, b) % 1000 + powm(a, b & 1023, 65521) + powm(b, 77, 40000); }
//# sort_index
static const int *key; static int cmp(const void *x, const void *y) { return key[*(const u8 *)x] - key[*(const u8 *)y]; }
static s32 t(s32 a, s32 b) { int v[6]; u8 o[6]; int i, r = 0; for (i = 0; i < 6; i++) v[i] = (a >> i * 4 & 15) * 8 + i, o[i] = i; key = v; qsort(o, 6, 1, cmp); for (i = 0; i < 6; i++) r = r * 6 + o[i]; return r; }
