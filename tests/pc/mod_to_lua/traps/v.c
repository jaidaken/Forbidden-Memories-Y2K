//# v1_nested_member_tag
int other(int a); struct Pos { s16 x; }; struct Unit { struct Pos at; int hp; }; static struct Unit me = {{-3}, 9};
static s32 t(s32 a, s32 b) { struct Unit k = me; k.at.x = a; k.hp = b; me = k; return me.at.x / 2 + me.hp / 3 + other(a); }
//@ other.c
struct Pos { u8 row, col; int z; }; struct Unit { int hp; struct Pos at[2]; }; static struct Unit he = {5, {{1, 2, 3}, {200, 255, -7}}};
int other(int a) { struct Pos *p = &he.at[a & 1]; p->row += 90; p->z -= a; he.at[0].col++; struct Unit k = he; k.hp = -k.hp; he.hp = k.hp / 2 + a % 100; return p->z / 2 + p->row + k.at[1].col; }
//@@
//# v1_shadow_block
struct S { u8 v; }; static struct S top = {250}; static int f(struct S *s) { s->v += 10; return s->v; }
static s32 t(s32 a, s32 b) { int r = f(&top); { struct S { int v, w; } s = {a, b}; s.v -= 1; r += s.v / 3 + s.w / 5; { struct S { s8 v; } s = {0}; s.v = b; r += s.v; } struct S z = s; r ^= z.w; } struct S y = top; y.v += 7; return r + y.v; }
//# v1_enum_tag
int other(int); enum Mode { IDLE = 3, RUN }; struct M { enum Mode m; u8 k; }; static struct M m; static s32 t(s32 a, s32 b) { m.m = a & 1 ? RUN : IDLE; m.k = b; return m.m * 1000 + m.k + other(a); }
//@ other.c
enum Mode { RUN = -9, IDLE }; struct M { s8 k; enum Mode m; }; static struct M m; int other(int a) { m.k = a; m.m = a & 2 ? RUN : IDLE; return m.k * m.m / 4; }
//@@
//# v2_return_game
static TestRecord get(int i) { return gTest_aRecords[i]; } static s32 t(s32 a, s32 b) { u8 k = get(a & 3).d; TestRecord r = get(b & 3); return r.a / 2 + k + r.list[3] * 40000 / 7 + (s16)r.d; }
//# v2_ternary_game
static s32 t(s32 a, s32 b) { TestRecord r = a & 1 ? gTest_aRecords[0] : gTest_aRecords[1]; TestRecord *p = &gTest_aRecords[2], q; q = *p; return r.a / 2 + (s8)r.d + q.c / 2 + (s8)q.a; }
//# v2_part_game
typedef struct { s16 x, y; } P2; static P2 mine; static s32 t(s32 a, s32 b) { TestRecord all[2] = {gTest_aRecords[a & 1], gTest_aRecords[2]}, *w = &all[1]; mine.x = w->at[0].x; mine.y = all[0].at[1].y; u8 k = mine.x; return mine.y / 2 + k + w->at[1].x / 3 + (s8)w->list[2]; }
//# v4_forms
static s32 t(s32 a, s32 b) { int x = a & 15, y = b & 15; if (x > 0 && (y = x -= 9)) y = x / 2 + y / 3; if ((x > 0 || (x = -7)) && x < 5) y += x / 2; if (!(x <= 0 || !(x -= 30))) y += x / 4 + (x >> 1); do y++; while (y > 0 && (y -= 11) > 0); return x * 100 + y / 3; }
//# v4_for_cond
static s32 t(s32 a, s32 b) { int r = 0; s8 k; for (int i = a & 31; i > 0 && (i -= 5) != 2; i -= 2) r += i / 2 + i % 3; for (k = b & 63; k < 100 && (k += 40) > 0;) r += (s8)(k + 30); return r; }
//# v4_deep
static int f(int p) { return p > 100; } static s32 t(s32 a, s32 b) { int n = a & 7; if (n >= 0 && n < 8 && (f(b) || (n -= 6) < 9) && n != 40) return n / 4 * 10 + n % 3; return n; }
//# v5_forms
struct V { s16 x; int y; }; static const int *kept = (const int[]){-7, 9, -100001}; struct T { const s8 *p; int n; };
static int sum(struct T q) { int r = 0; for (int i = 0; i < q.n; i++) r = r * 3 + q.p[i] / 2; return r; }
static s32 t(s32 a, s32 b) { int i = (u32)a % 3; u8 k = kept[i]; return (struct V[]){{-7, 3}, {8, -9}, {-300, 5}}[i].x / 2 + (s16[4]){[2] = -9}[i + 1] / 2 + kept[i] / 2 + k + sum((struct T){(const s8[]){-5, 7, -128}, 3}) + (int[2][2]){{-3, 5}, {-9}}[a & 1][0] / 2; }
//# v5_text_list
static int len(const char *const *w) { int n = 0; for (; *w; w++) n = n * 7 + (int)strlen(*w) + (*w)[0]; return n; } static s32 t(s32 a, s32 b) { return len((const char *const[]){"one", a & 1 ? "two" : "three", "x", NULL}) + (u8)(b & 1); }
//# v6_forms
#define HELP "Menu\n    Up   move\n\tOK\ttake\n   \n  Back  leave  \n   "
static const char *const pages[] = {"a\n b\n  c\n   d", HELP, "  x\n\n\n  y\n\\n   z\n \\\n  q"}; static char big[] = "1\n  2\n  3\n  4\n   ";
static s32 t(s32 a, s32 b) { const char *p = pages[(u32)a % 3]; u32 h = 0; for (; *p; p++) h = h * 31 + *p; for (int i = 0; big[i]; i++) h = h * 31 + big[i]; char s[64]; snprintf(s, sizeof s, "%d\n  %d\n   %s\n  \"q\"", a, b & 7, "z"); LOG("%s|" HELP, s); return (s32)h; }
//# v8_forms
struct R { char nick[6]; char tag[2]; u8 n; s16 v[2]; }; static struct R r[2];
static s32 t(s32 a, s32 b) { FILE *f = hh->open_data(hh, "notes.txt", "wb"); char in[80], c = a, line[20]; int n, i, h = 0, m; if (!f) return 0; m = snprintf(line, sizeof line, "%d", b); struct R *p = &r[a & 1]; snprintf(p->nick, sizeof p->nick, "%d", a & 999); p->tag[0] = 'x'; p->n = b; p->v[1] = a;
  h += (int)fwrite(p->nick, sizeof p->nick, 1, f); h += (int)fwrite(p->tag, 1, 2, f); fwrite(&c, 1, 1, f); fwrite(line + 1, 1, m - 1, f); fwrite("a\0b", 1, 4, f); fwrite(&p->n, 1, 1, f); fwrite(line, 1, strlen(line) + 1, f); fwrite(line, sizeof *line, sizeof line, f); fclose(f); for (i = 0; i < 20; i++) line[i] = i < m ? line[i] : 0;
  f = hh->open_data(hh, "notes.txt", "rb"); n = (int)fread(in, 1, sizeof in, f); fclose(f); for (i = 0; i < n - 20 + m + 1; i++) h = h * 31 + in[i]; return h + n; }
//# v8_s16
static s32 t(s32 a, s32 b) { s16 v[3] = {a, b, -2}, w[3] = {0}; FILE *f = hh->open_data(hh, "notes.txt", "wb"); if (!f) return 0; int k = (int)fwrite(v, sizeof *v, 3, f); fclose(f); f = hh->open_data(hh, "notes.txt", "rb"); k += (int)fread(w, sizeof *w, 3, f); fclose(f); return w[0] + w[1] * 3 + w[2] + k; }
//# v10_forms
typedef struct { int n; int k; } L; static const L levels[3] = {{4, 1}, {2, 2}, {7, 3}}; static L now = {5, 0}, *cur = &now; static int lim[3] = {5, 3, 6}; static const int lims[2][3] = {{2, 9, 4}, {8, 1, 1}};
static void swap(L *x, L *y) { L k = *x; *x = *y; *y = k; } static void turn(int k) { static L two[2] = {{6, 6}, {1, 1}}; cur = k & 1 ? &two[0] : &two[1]; } static void (*const act[])(L *, L *) = {swap};
static s32 t(s32 a, s32 b) { int i, r = 0; L x = {a & 7, 0}, y = {b & 7, 1}; now = levels[0]; cur = &now; for (i = 0; i < x.n; i++) { r += i; if (i == 2) swap(&x, &y); } for (i = 0; i < y.n; i++) { r += i * 10; if (i == 1) act[0](&x, &y); } for (i = 0; i < cur->n; i++) { r += 100; if (i == (a & 3)) turn(b); } for (i = 0; i < lim[1]; i++) { r += 1000; if (i == 1) memcpy(lim, lims[a & 1], sizeof lim); } return r + i; }
//# v11_forms
static s32 t(s32 a, s32 b) { char s[8] = "q\xE9\xFFz"; const char *w = "\xFE" "b"; int k = 0x1E9; u8 c = 0xFF; char *p = strchr(s, k), *q = strrchr(s, c); s16 h = a; int m = tolower('Q') - 'z'; int e = abs(h) / 3 + abs(-7 + (a & 1)) + (int)strlen(strchr(w, 'b')); return (p ? (int)(p - s) : -9) * 10 + (q ? (int)(q - s) : -9) + m / 5 * 100 + e + (toupper(a & 0x7F) - 90) / 4; }
//# v12_text_kept
static u32 sum(const u8 *p) { u32 h = 7; while (*p) h = h * 33 + *p++; return h; } static const u8 *seen[12]; static const u8 *as_bytes(const char *s) { return (const u8 *)s; }
static s32 t(s32 a, s32 b) { static const char *const w[12] = {"a", "bb", "c", "dd", "e", "ff", "g", "hh", "i", "jj", "k", "ll"}; u32 h = 0; int i; for (i = 0; i < 12; i++) seen[i] = as_bytes(w[(i + (a & 3)) % 12]); for (i = 0; i < 12; i++) h = h * 5 + sum(seen[i]); return (s32)h + b % 2; }
//# v12_text_view
static char line[16]; static const u8 *view; static s32 t(s32 a, s32 b) { snprintf(line, sizeof line, "%d", a); view = (const u8 *)line; int r = view[0]; snprintf(line, sizeof line, "%d", b); return r * 1000 + view[0] * 10 + view[1]; }
//# v12_text_two
static int same(const char *x, const char *y) { const u8 *p = (const u8 *)x, *q = (const u8 *)y; while (*p && *p == *q) p++, q++; return *p - *q; } static int most(const char *s, int d) { if (!d) return same(s, "5"); char n[12]; snprintf(n, sizeof n, "%s%d", s, d); int r = most(n, d - 1); return r * 3 + same(s, n); }
static s32 t(s32 a, s32 b) { char s[12]; snprintf(s, sizeof s, "%d", a & 63); return most(s, 5) + most("", b & 3); }
