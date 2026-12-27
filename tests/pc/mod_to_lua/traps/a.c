//# indent
static const char *const help = "One\n  two\n  three\n    four\n";
static s32 t(s32 a, s32 b) { int n = 0; const char *p; for (p = help; *p; p++) n = n * 3 + *p; LOG("%s", help); return n + a - b; }
//# indent_log
static s32 t(s32 a, s32 b) { LOG("A\n   b\n   c\n   d %d", a); return b; }
//# embedded_nul
static const char pack[] = "one\0two\0three\0";
static s32 t(s32 a, s32 b) { const char *p = pack; int n = 0, sum = 0; while (*p) { sum += (int)strlen(p) * ++n; p += strlen(p) + 1; } return sum * 10 + (int)sizeof pack + (a & b); }
//# nul_in_format
static s32 t(s32 a, s32 b) { char s[20]; int n = snprintf(s, sizeof s, "a%cb%d", 0, a & 7); return n * 100 + (int)strlen(s) + s[2] + s[3] + (b & 1); }
//# u8_text
static s32 t(s32 a, s32 b) { u8 s[16]; int i, n = 0; snprintf((char *)s, sizeof s, "%c\xE9\xFF%d", a & 0x7F | 1, b & 63); for (i = 0; s[i]; i++) n += s[i]; return n; }
//# char_sum
static s32 t(s32 a, s32 b) { char s[16]; u32 h = 5381; const char *p; snprintf(s, sizeof s, "\xE9%d\xFF", a & 255); for (p = s; *p; p++) h = h * 33 + *p; return (s32)h + b; }
//# memset_int
static s32 t(s32 a, s32 b) { s32 v[4]; s16 w[4]; memset(v, 1, sizeof v); memset(w, -1, sizeof w); memset(v, a & 0xFF, 8); return v[0] ^ v[2] + w[1] + (b & 3); }
//# memset_struct_ff ! give each field its value
struct S { u8 a; s16 b; u32 c; s8 d[3]; }; 
static s32 t(s32 a, s32 b) { struct S s; memset(&s, 0xFF, sizeof s); return s.a + s.b + (s32)(s.c >> 5) + s.d[1] + (a ^ b); }
//# memcmp_ints ! memcmp
static s32 t(s32 a, s32 b) { s32 x[2] = {a & 0x1FF, 5}, y[2] = {b & 0x1FF, 5}; int r = memcmp(x, y, sizeof x); return r < 0 ? -1 : r > 0; }
//# memcmp_struct ! memcmp of structures
struct S { s16 x, y; }; 
static s32 t(s32 a, s32 b) { struct S p = {a & 3, 300}, q = {b & 3, 300}; return memcmp(&p, &q, sizeof p) == 0; }
//# promoted
static s32 t(s32 a, s32 b) { u8 x = a, y = b; s8 z = a; u16 w = b; return (x - y > 0) + (~x < 0) * 2 + ((u8)~x == 255 - x) * 4 + (z == x) * 8 + ((x << 24) < 0) * 16 + (w * w > 0) * 32 + (-x >> 1); }
//# mixed_compare
static s32 t(s32 a, s32 b) { u32 u = b & 0xFF; s16 s = a; return (s < u) + (a > (s64)u) * 2 + (-1 > (s32)sizeof(int)) * 4 + (a < 5u ? 8 : 0) + ((a & 1 ? -1 : u) > 100) * 16; }
//# ternary_types
static s32 t(s32 a, s32 b) { u32 u = b; s64 r = a & 1 ? a : u; double d = a & 2 ? a : 0.5; return (s32)(r >> 32) + (s32)(d / 2); }
//# compound_narrow
static s32 t(s32 a, s32 b) { u8 x = a; s8 y = b; u16 z = a; s16 w = b; x += y; y *= 3; z -= x; w <<= 3; x >>= 1; y /= 2; z %= 7; w ^= z; x |= y; y = x++ + 1; z = --w; return x + y * 256 + z + w * 3; }
//# compound_float
static s32 t(s32 a, s32 b) { int i = a & 0xFFF; u8 c = b; s16 s = a; i *= 1.5; c *= 0.5f; s += 0.7; i -= 0.3f; c += 1.9; return i + c * 7 + s; }
//# compound_unsigned
static s32 t(s32 a, s32 b) { s32 i = a; s16 k = b; i /= 3u; k /= 2u; i >>= 1u; i %= 1000u; return i + k; }
//# shift_types
static s32 t(s32 a, s32 b) { s8 x = a; u8 n = b & 7; return (x << n) + (x >> n) + ((u32)x >> n) + (s32)((u64)(u32)a << 8 >> 16) + (1 << 31 >> (n + 1)); }
//# float_loop
static s32 t(s32 a, s32 b) { float f; int n = 0; double e; for (f = 0; f < 1; f += 0.1f) n++; for (e = 0; e < 1; e += 0.1) n += 100; for (f = 1; f > (a & 7) * 0.01f + 0.001f; f *= 0.7f) n++; return n + b; }
//# float_int
static s32 t(s32 a, s32 b) { float f = a; double d = b; f = f / 7; d /= 3; return (s32)f + (s32)d + (s16)(s32)f + (int)(f * 0.001f + 0.5f) + (f < 0) + (s32)(a / 2 * 1.0f / 3); }
//# printf_forms
static s32 t(s32 a, s32 b) { LOG("%5.3d|%-6u|%+i|% d|%#o|%#X|%08.3f|%.0f|%e|%g|%c|%%|%5s|%.2s|%-4s|", a & 63, (u32)b, a, b, a & 255, b, a / 16.0, b / 4.0, a * 1.0, b / 8.0, 'A' + (a & 15), "ab", "xyz", "q"); return 0; }
//# printf_star
static s32 t(s32 a, s32 b) { char s[40]; int n = snprintf(s, sizeof s, "%*d|%-*d|%.*f|%.*s", a & 7, b & 99, b & 7, a & 99, a & 3, b / 100.0, b & 3, "hello"); LOG("%s %d", s, n); return n; }
//# printf_h
static s32 t(s32 a, s32 b) { LOG("%hd %hhu %hx %hhd %ld %lu %llx %zu", (s16)a, (u8)b, (u16)a, (s8)b, (long)a, (unsigned long)(u32)b, (unsigned long long)(u32)a, sizeof(int)); LOG("%u %x %d", a, b, (u32)a); return 0; }
//# snprintf_cut_ret
static s32 t(s32 a, s32 b) { char s[6]; int n = snprintf(s, sizeof s, "%d-%d", a, b); return n * 100 + (int)strlen(s) + s[strlen(s) - 1]; }
//# snprintf_self
static s32 t(s32 a, s32 b) { char s[40] = "x"; int i; for (i = 0; i < (a & 3); i++) { size_t n = strlen(s); snprintf(s + n, sizeof s - n, ",%d", b & 15); } LOG("%s", s); return (int)strlen(s); }
//# strncpy_pad
static s32 t(s32 a, s32 b) { char s[8] = "zzzzzzz"; int i, n = 0; strncpy(s, a & 1 ? "ab" : "abcdefghijk", 5); for (i = 0; i < 8; i++) n = n * 5 + s[i]; return n + b; }
//# array_init_text
static s32 t(s32 a, s32 b) { char s[5] = "ab", q[3] = {'x'}, k[] = "hey"; return s[4] + s[1] * 2 + q[1] + q[0] + (int)sizeof k + k[3] + a % 5 + b % 3; }
//# continue_do
static s32 t(s32 a, s32 b) { int n = 0, i = 0; do { if (i == (a & 3)) continue; n += i * 10; } while (n++, ++i < (b & 7)); return n; }
//# continue_for
static s32 t(s32 a, s32 b) { int n = 0, i, j; for (i = 0, j = 9; i < j; i++, j -= n & 1) { if (i & 1) continue; if (n > 40) break; n += j + (a & 3); } return n * 100 + i * 10 + j + b; }
//# loop_bound_changes
static s32 t(s32 a, s32 b) { int n = b & 7, i, r = 0; for (i = 0; i < n; i++) { r += i; if (r == 3) n++; if (i == 5) n = 0; } return r * 100 + i + n + a; }
//# loop_static_counter
static int i_;
static int look(void) { return i_ * 3; }
static s32 t(s32 a, s32 b) { int r = 0; for (i_ = 0; i_ < 5; i_++) { r += look(); if (r > (a & 31)) break; } return r * 10 + i_ + b; }
//# loop_field_counter
static struct { int i, n; } s;
static int look(void) { return s.i + s.n; }
static s32 t(s32 a, s32 b) { int r = 0; s.n = b & 7; for (s.i = 0; s.i < s.n; s.i++) { r += look(); if (r & 1) s.n--; } return r * 10 + s.i + a; }
//# loop_unsigned_down
static s32 t(s32 a, s32 b) { unsigned i; u8 k; int r = 0; for (i = a & 7; i < 8; i--) r += i + 1; for (k = 250; k >= 250; k++) r++; for (i = b & 3; i-- > 0;) r += 100; return r + (int)i; }
//# loop_u8_wrap
static s32 t(s32 a, s32 b) { u8 i; int r = 0; for (i = 200; i != 10; i += 2) { r += 1; } for (i = 0; i < 300; i++) if (++r > 3000 + (a & 15)) break; return r + i + b; }
//# loop_counter_after_continue_addr
static void bump(int *p) { ++*p; }
static s32 t(s32 a, s32 b) { int i, r = 0; for (i = 0; i < 10; i++) { if (i == (a & 7)) bump(&i); r += i; } return r * 10 + i + b; }
//# switch_mid
static s32 t(s32 a, s32 b) { int r = 0; switch (a & 7) { default: r += 1; case 1: r += 2; break; case 2: case 3: r += 4; if (b & 1) break; case 5: r += 8; { int k = r; r += k; } break; case 6: return -1; } return r; }
//# switch_in_loop
static s32 t(s32 a, s32 b) { int i, r = 0; for (i = 0; i < 6; i++) { switch ((a >> i) & 3) { case 0: continue; case 1: r += i; break; case 2: r *= 2; default: r++; } r += 10; if (r > (b & 127)) break; } return r * 7 + i; }
//# switch_u8
static s32 t(s32 a, s32 b) { u8 k = a; s8 m = b; int r; switch ((u8)(k + 1)) { case 0: r = 1; break; case 255: r = 2; break; default: r = 3; } switch (m) { case -1: r += 10; break; case 0x7F: r += 20; } switch (a & 1 ? 'a' : 'b') { case 'a': r += 100; } return r; }
//# goto_retry
static s32 t(s32 a, s32 b) { int n = a & 15, r = 0; again: r++; if (n > 0) { n -= 3; if (n & 1) goto again; n--; goto again; } if (b & 1) goto out; r += 50; out: return r; }
//# comma_order
static int k; static int f(int x) { k = k * 3 + x; return k & 15; }
static s32 t(s32 a, s32 b) { k = a & 7; int r = (f(1), f(2)) + f(b & 3); r += (k & 1) ? f(4) : (f(5), f(6)); return r * 100 + (k & 0xFFF); }
//# logic_value
static int k; static int f(int x) { k += x; return x & 1; }
static s32 t(s32 a, s32 b) { k = 0; int r = (f(a & 3) && f(b & 3)) + !f(5) * 2 + ((f(2) || f(3)) == 1); int q = a & 1 && (b & 2 || f(9)); return r * 100 + k * 1000 + q; }
//# assign_value
static s32 t(s32 a, s32 b) { u8 c; s16 s; int i, r; r = c = a; i = s = b; if ((c = b & 0x1FF) > 200) r++; while ((i = i / 2) != 0) r++; r += (c += 100) > 90; return r + s; }
//# postfix_index
static s32 t(s32 a, s32 b) { int v[6] = {1, 2, 3, 4, 5, 6}, i = a & 1; int *p = v; v[i++] = i & 0; *p++ += 5; p[1]++; *++p = *p; v[i] = v[i - 1]++ + 2; return v[0] + v[1] * 10 + v[2] * 100 + v[3] * 1000 + i + (int)(p - v) + b; }
//# struct_alias
struct S { int x; struct { int y[2]; } in; }; 
static s32 t(s32 a, s32 b) { struct S p = {a, {{b, 1}}}, q = p, v[2]; struct S *r = &p; q.in.y[1]++; v[0] = *r; v[1] = v[0]; r->in.y[0] = 7; v[1].in.y[0]--; r = v; r[1] = q; q.x = 0; return p.in.y[0] + v[0].in.y[0] + v[1].in.y[1] + (v[1].x ^ q.x); }
//# struct_return
struct P { s16 x, y; }; static struct P g; static struct P get(void) { return g; } static struct P *at(void) { return &g; }
static s32 t(s32 a, s32 b) { g.x = a; g.y = b; struct P p = get(), *q = at(); q->x++; g = p; p.x = 9; *at() = get(); return g.x * 3 + q->y + p.x; }
//# struct_swap
struct P { int x, y; }; 
static s32 t(s32 a, s32 b) { struct P v[3] = {{a, 1}, {b, 2}, {3, 3}}, *p = &v[0], *q = &v[2], s; s = *p; *p = *q; *q = s; p->x += 5; s.y = 9; return v[0].x + v[2].x / 3 + v[2].y; }
//# array_alias
static s32 t(s32 a, s32 b) { int m[3][4] = {{0}}, *row = m[1], (*pm)[4] = m; row[2] = a & 63; pm[1][3] = b & 63; pm++; (*pm)[0] = 4; m[2][0] = (*pm)[2] + *(*(m + 1) + 3); return row[0] + m[2][0] + row[4]; }
//# ptr_compare
static s32 t(s32 a, s32 b) { static int v[8]; int *p = v + (a & 7), *q = &v[b & 7]; int n = 0; if (p < q) n = 1; if (p == q) n += 2; n += (int)(q - p) * 10; if (!p) n = 0; p = NULL; return n + (p == NULL) + (q >= v) * 1000; }
//# union_bits
static s32 t(s32 a, s32 b) { union { float f; u32 u; } x; x.f = (a & 0xFFFF) / 3.0f; return (s32)(x.u >> 3) + b % 7; }
//# union_bytes
static s32 t(s32 a, s32 b) { union { u32 w; u8 b[4]; s16 h[2]; } x; x.w = a; x.b[1] ^= b; return x.h[0] + x.b[3]; }
//# bitfields
static struct { unsigned a : 3, b : 5; int c : 4; unsigned long long d : 40; } s;
static s32 t(s32 a, s32 b) { s.a = a; s.b += b; s.c = a ^ b; s.d = (unsigned long long)(u32)a << 10; s.a++; s.c -= 9; int r = s.a = b; return s.a + s.b * 8 + s.c * 1000 + r + (s32)(s.d >> 20) + (s.a - 8 < 0); }
//# enum_negative
enum E { NEG = -3, Z, BIG = 0x7FFFFFFF }; enum U { UA, UB };
static s32 t(s32 a, s32 b) { enum E e = NEG; enum U u = UA; e++; return (u - 1 > 0) + (e < 0) * 2 + e + (BIG & a) % 9 + b % 3; }
//# recursion
static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
static void perm(int *v, int n, int *count) { if (n == 1) { *count += v[0] * v[2]; return; } for (int i = 0; i < n; i++) { perm(v, n - 1, count); int j = n % 2 ? 0 : i, s = v[j]; v[j] = v[n - 1]; v[n - 1] = s; } }
static s32 t(s32 a, s32 b) { int v[4] = {a & 7, 2, 3, b & 7}, c = 0; perm(v, 4, &c); return c * 100 + fib(a & 7); }
//# local_shadow
static s32 t(s32 a, s32 b) { int x = a & 7; { int x = b & 7; x++; a += x; { int a = x; x = a * 2; } b += x; } for (int x = 0; x < 3; x++) { int b = x; a += b; } return x + a + b; }
//# lua_names
static int end = 3, local = 2, nil = 7, then; static int function(int repeat) { return repeat * 2; } static int type(int string) { return string + 1; } static int self, table[3] = {1, 2, 3}, yfm = 4, math = 5, error;
static s32 t(s32 a, s32 b) { int and = a & 7, or = b & 7, not = 1, in = 2, elseif = 3; then = and + or; error = then; self = yfm + math; return function(end) + type(local) + nil + not + in + elseif + then + table[in] + error + self; }
//# hosty_names
static int frame(int x) { return x + 1; } static int init(void) { return 5; } static int stop(int x) { return x * 2; } static int reset, overlay = 3; static int place(int x) { return x - 1; } static int s32_(int x) { return x; } static int str(int x) { return x ^ 1; } static int put = 4, divide = 5, add = 6, copy = 7, start = 8, move = 9;
static s32 t(s32 a, s32 b) { char s[8]; reset++; snprintf(s, sizeof s, "%d", a / 7 & 15); return frame(a & 15) + init() + stop(b & 3) + overlay + place(3) + s32_(4) + str(9) + put + divide + add + copy + start + move + s[0] + (reset & 3); }
