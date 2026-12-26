//# side_static_ptr
static struct { int v[4]; int n; } bag; static int *top = bag.v; static void push(int x) { if (top < bag.v + 4) *top++ = x; } static int pop(void) { return top > bag.v ? *--top : -1; }
static s32 t(s32 a, s32 b) { push(a); push(-b / 3); int r = pop() / 2; if (a & 1) push(r); u8 k = pop(); return r + k + (int)(top - bag.v); }
//# struct_by_index_swap
struct E { s16 x; u8 k; char n[6]; }; static struct E e[3] = {{1, 2, "one"}, {-9, 250, "two"}, {7, 7, "three"}};
static s32 t(s32 a, s32 b) { int i = (u32)a % 3, j = (u32)b % 3; struct E tmp = e[i]; e[i] = e[j]; e[j] = tmp; e[i].k += 9; tmp.n[0] = 'X'; e[j].x = -e[j].x; return e[0].x * 100 + e[1].k + e[2].n[0] + tmp.x / 2; }
//# nested_calls_args
static int log_[8], n_; static int note(int x) { log_[n_++ & 7] = x; return x; }
static s32 t(s32 a, s32 b) { n_ = 0; int r = note(a & 3) + note(b & 3) * note(5) - (note(1) ? note(2) : note(3)); note(r > 3 && note(9)); r = r * 10 + n_; for (int i = 0; i < n_ && i < 8; i++) r = r * 3 + log_[i]; return r; }
//# string_builder
static char out[32]; static int len; static void ch(char c) { if (len < (int)sizeof out - 1) { out[len++] = c; out[len] = 0; } } static void st(const char *s) { while (*s) ch(*s++); } static void nu(int v) { if (v < 0) { ch('-'); v = -v; } if (v > 9) nu(v / 10); ch('0' + v % 10); }
static s32 t(s32 a, s32 b) { len = 0; out[0] = 0; st("a="); nu(a % 10000); st(", b="); nu(b % 100); LOG("%s", out); return len; }
//# text_compare_ptr
static s32 t(s32 a, s32 b) { static const char *const w[] = {"no", "yes", NULL}; const char *s = "yes"; int i; for (i = 0; w[i]; i++) if (!strcmp(w[i], s)) break; char q[8]; strcpy(q, w[a & 1]); q[0] ^= 0x20; return i * 100 + q[0] + (strcmp(q, "Yes") == 0) + b % 3; }
//# signed_char_table
static const char map[3][6] = {"#..#.", ".##..", "#####"}; 
static s32 t(s32 a, s32 b) { int x, y, n = 0; for (y = 0; y < 3; y++) for (x = 0; map[y][x]; x++) if (map[y][x] == '#') n += (x + 1) * (y + 1); const char *row = map[(u32)a % 3]; while (*row == '#') row++, n += 100; return n + (int)strlen(map[1]) + (b & 1); }
//# range_through_param_ptr
static void clampi(int *v, int lo, int hi) { if (*v < lo) *v = lo; if (*v > hi) *v = hi; } static s32 t(s32 a, s32 b) { int x = a, y = b; clampi(&x, -100, 100); clampi(&y, 0, 9); u8 k = x; return x / 3 * 1000 + k + y; }
//# range_struct_return
struct P { int q, r; }; static struct P divm(int a, int b) { struct P p; p.q = a / b; p.r = a % b; if (p.r < 0) { p.r += b; p.q--; } return p; } static s32 t(s32 a, s32 b) { struct P p = divm(a, 60), z = divm(p.q, 24); u8 k = z.q; return p.r * 100 + z.r + k + divm(b, 7).r; }
//# range_union_cond
static s32 t(s32 a, s32 b) { int x = 5; if (a > 0) x = a; else if (b < 0) x = b; int y = x > 1000 ? x - 5000 : x; s8 c = y; return y / 7 + c + (x == 5 ? 0 : x % 3); }
//# range_switch
static s32 t(s32 a, s32 b) { int d = 0; switch (a & 3) { case 0: d = -1; break; case 1: d = 300; /* fall */ case 2: d += 7; default: d *= -3; } u8 k = d; return d / 2 + k; }
//# u32_bits
static s32 t(s32 a, s32 b) { u32 x = a; int n = 0, lead = 0; for (; x; x &= x - 1) n++; for (x = a; x && !(x & 0x80000000u); x <<= 1) lead++; x = (u32)a; x = (x & 0xFF00FF00u) >> 8 | (x & 0x00FF00FFu) << 8; x = x << 16 | x >> 16; return n * 100 + lead + (s32)(x >> 7) + (s32)((x >> 31) ? -1 : 1); }
//# color_mix
static s32 t(s32 a, s32 b) { u32 c = (u32)a & 0xFFFFFF, d = (u32)b & 0xFFFFFF; int s = a & 255; u32 rb = ((c & 0xFF00FF) * (256 - s) + (d & 0xFF00FF) * s) >> 8 & 0xFF00FF, g = ((c & 0xFF00) * (256 - s) + (d & 0xFF00) * s) >> 8 & 0xFF00; u8 r = c >> 16, q = (r * 77 + (u8)(c >> 8) * 150 + (u8)c * 29) >> 8; return (s32)(rb | g) + q; }
