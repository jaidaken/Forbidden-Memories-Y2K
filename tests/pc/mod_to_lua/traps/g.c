//# structs_two_files
int other(int a);
typedef struct { int first; s16 n; } Row_; struct Item { s16 cost; int n; }; static struct Item mine = {3, -5};
static s32 t(s32 a, s32 b) { mine.n = a; mine.cost = b; return mine.n / 3 + mine.cost + other(b); }
//@ other.c
struct Item { u8 n; int cost; }; static struct Item his = {200, 1000};
int other(int a) { struct Item k = his; k.n += a; k.cost -= a; his = k; return k.n + k.cost % 1000; }
//@@
//# structs_two_files_extra
int other(int a);
struct Item { int n; }; static struct Item mine[2];
static s32 t(s32 a, s32 b) { mine[0].n = a; mine[1] = mine[0]; mine[0].n = b; return mine[1].n / 3 + mine[0].n / 5 + other(b); }
//@ other.c
struct Item { int n, cost, more; }; static struct Item his[2];
int other(int a) { his[0].cost = a; his[0].more = 7; his[1] = his[0]; his[0].cost = 1; return his[1].cost / 9 + his[1].more; }
//@@
//# structs_two_functions
static int one(int a) { struct S { int x, y; } s = {a, 9}, k = s; k.y += 1; return k.x / 2 + k.y; }
static int two(int a) { struct S { int z; } s = {a}, k = s; k.z *= 3; return k.z; }
static s32 t(s32 a, s32 b) { return one(a) + two(b % 1000); }
//# structs_two_functions_types
static int one(int a) { struct S { int x; } s = {a}; return s.x / 2; }
static int two(int a) { struct S { u8 x; } s; s.x = a; s.x += 200; return s.x; }
static s32 t(s32 a, s32 b) { return one(a) + two(b); }
//# typedef_two_files
int other(int a);
typedef struct { int n; } Item; static Item mine; 
static s32 t(s32 a, s32 b) { mine.n = a; Item k = mine; return k.n / 3 + other(b); }
//@ other.c
typedef struct { u8 n; int v; } Item; static Item his;
int other(int a) { his.n += a; his.v = a; Item k = his; return k.n + k.v / 3; }
//@@
//# enum_two_files
int other(int a); enum Kind { A_, B_, C_ }; static enum Kind k; 
static s32 t(s32 a, s32 b) { k = a & 1 ? C_ : B_; return k * 10 + other(b); }
//@ other.c
enum Kind { X_ = 5, C_, B_ = -4 }; int other(int a) { enum Kind k = a & 1 ? C_ : B_; return k / 3; }
//@@
//# macro_two_files
int other(int a);
#define STEP 3
#define LIMIT (STEP * 2)
static s32 t(s32 a, s32 b) { return a / STEP + LIMIT + other(b); }
//@ other.c
#define STEP 7
#define LIMIT 100
int other(int a) { return a % STEP + LIMIT; }
//@@
