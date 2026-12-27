/* Structures, arrays and pointers, the mod's own and the game's. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <stdlib.h>
#include <string.h>

typedef struct { int id, weight; s8 marks[3]; } Card;
typedef struct { Card cards[4]; int count; const Card *best; } Hand;
typedef struct Link { struct Link *next; int value; } Link;
typedef struct { int (*first)(int); int (*second)(int); } Rules;

static Card table[8];
static int grid[3][4];
static u16 lookup[] = {5, 10, 15, 20, 25, 30, 35, 40};
static TestRecord shadow;

static Card make(int id)
{
    Card c = {0};
    c.id = id;
    c.weight = id * 3 & 63;
    c.marks[id & 1] = (s8)id;
    return c;
}
static int by_value(Card c)
{
    c.id += 100;
    c.marks[0]++;
    return c.id + c.weight + c.marks[0];
}
static void change(Card *c, int by)
{
    c->weight += by;
    c->marks[2] = (s8)by;
}
static void swap(int *a, int *b)
{
    int kept = *a;
    *a = *b;
    *b = kept;
}
static int twice(int n) { return n * 2; }
static int less(int n) { return n - 9; }

static s32 copies(s32 a, s32 b)
{
    Card one = make(a & 31), two = one, three[2];
    two.weight += 7;
    three[0] = two;
    three[1] = one;
    two.marks[1] = 9;
    three[1].id = b & 15;
    table[a & 7] = three[0];
    three[0].weight = 0;
    return by_value(one) * 1000 + one.id + two.marks[1] + three[1].id * 7 + table[a & 7].weight + table[a & 7].marks[1];
}
static s32 pointers(s32 a, s32 b)
{
    Card cards[4], *p = &cards[1];
    int i, sum = 0;
    for (i = 0; i < 4; i++) cards[i] = make(a + i & 15);
    change(p, b & 15);
    change(&cards[a & 3], 2);
    p->id = 77;
    for (i = 0; i < 4; i++) sum = sum * 5 + cards[i].id + cards[i].weight + cards[i].marks[2];
    return sum;
}
static s32 walking(s32 a, s32 b)
{
    const u16 *p = lookup + (a & 3), *end = lookup + 8;
    int sum = 0;
    while (p < end) sum = sum * 3 + *p++;
    p -= 2;
    sum += p[1] - *p + (int)(end - p) + (p == lookup + 6);
    lookup[b & 7] ^= 1;
    return sum;
}
static s32 swapping(s32 a, s32 b)
{
    int x = a, y = b, row[3] = {a & 7, b & 7};
    swap(&x, &y);
    swap(&row[0], &row[2]);
    swap(&grid[a & 1][1], &row[1]);
    return x - y + row[0] * 100 + row[1] * 10 + row[2] + grid[1][1];
}
static s32 allocated(s32 a, s32 b)
{
    int i, n = (a & 7) + 1, sum = 0;
    int *numbers = malloc(n * sizeof *numbers);
    Card *cards = calloc(n, sizeof(Card));
    Link *head = NULL, *at;
    if (!numbers || !cards) return -1;
    for (i = 0; i < n; i++) numbers[i] = b >> i & 15, cards[i].id = numbers[i] + 1;
    for (i = 0; i < 3; i++) {
        at = calloc(1, sizeof *at);
        at->value = cards[i % n].id;
        at->next = head;
        head = at;
    }
    for (at = head; at != NULL; at = at->next) sum = sum * 20 + at->value;
    while (head) at = head->next, free(head), head = at;
    free(numbers);
    free(cards);
    return sum;
}
static s32 functions(s32 a, s32 b)
{
    static const Rules rules = {twice, less};
    int (*f)(int) = a & 1 ? rules.first : less;
    return f(b & 0xFFFF) + rules.second(a & 0xFFF) + (f == less);
}
static s32 blocks(s32 a, s32 b)
{
    int from[6] = {1, 2, 3, 4, 5, 6}, to[6];
    u8 bytes[5];
    Card c = make(a & 15), d;
    memcpy(to, from, sizeof to);
    memmove(to + 1, to, 4 * sizeof(int));
    memset(bytes, a, sizeof bytes);
    memset(&grid[0], 0, sizeof grid[0]);
    memcpy(&d, &c, sizeof d);
    c.weight = 0;
    memset(&c, 0, sizeof c);
    return to[1] + to[2] * 10 + to[4] * 100 + bytes[4] * 1000 + d.weight + c.id + (b & 1);
}
static s32 nested(s32 a, s32 b)
{
    Hand hand = {{{1, 2, {3}}, {4, 5}}, 2}, other;
    int i;
    hand.cards[2] = make(b & 31);
    hand.count++;
    hand.best = &hand.cards[a & 1];
    for (i = 0; i < hand.count; i++)
        if (hand.cards[i].weight > hand.best->weight) hand.best = &hand.cards[i];
    other = hand;
    other.cards[1].id = 50;
    grid[a & 1][b & 3] += other.count;
    return hand.best->id + hand.cards[1].id * 100 + other.cards[1].id * 10000 + grid[a & 1][b & 3];
}
static s32 game_records(s32 a, s32 b)
{
    TestRecord *r = &gTest_aRecords[a & 3];
    const int i = b & 3;
    r->a += (s16)b;
    r->b = b;
    r->c = a;
    r->d = r->d * 3 - b;
    r->list[i] = r->a ^ r->b;
    r->at[i & 1].y -= 7;
    gTest_aRecords[i].at[1].x++;
    gTest_wFlags |= 1 << (a & 15);
    gTest_bSigned = gTest_bSigned * 2 + 1;
    gTest_adwNumbers[a & 7] = r->a + r->b + r->c;
    return r->a + r->b * 3 + r->c * 5 + r->d + r->list[i] + gTest_wFlags + gTest_bSigned;
}
static s32 game_pointers(s32 a, s32 b)
{
    TestRecord *r = gTest_pFirst;
    int n = 0;
    while (r != NULL && n < (a & 7)) r = r->next, n++;
    if (!r) r = &gTest_aRecords[b & 3];
    r->next = b & 4 ? NULL : &gTest_aRecords[(b >> 3) & 3];
    gTest_pFirst = ModelEffect_GetCoefficient(a & 3);
    return (s32)(r - gTest_aRecords) + n * 10 + (r->next == gTest_pFirst) * 100;
}
static s32 game_bits(s32 a, s32 b)
{
    TestRecord *r = &gTest_aRecords[1];
    r->low = a;
    r->middle += b;
    r->high ^= a >> 3;
    return (s32)(r->low + r->middle * 3 + r->high);
}
static s32 game_copies(s32 a, s32 b)
{
    TestRect one = {(s16)a, (s16)b, 3, 4}, two;
    s32 found = Ai_FindFavorableFieldTarget(&one);
    two = one;
    two.w++;
    one.x = 0;
    found += Ai_FindFavorableFieldTarget(&two);
    gTest_aRecords[2] = gTest_aRecords[a & 1];
    shadow.d = b;
    BuildDeck_AddCard(&shadow, a & 255);
    return found + one.x + shadow.d + shadow.a;
}
static s32 written(s32 a, s32 b)
{
    const TestRecord *r;
    int count = Cards_MonsterEffects(a & 3, &r), i, sum = 0;
    for (i = 0; i < count; i++) sum = sum * 3 + r[i].a + r[i].at[0].y;
    return sum + (b & 1);
}
static s32 overlaid(s32 a, s32 b)
{
    union { s32 whole; s16 half[2]; u8 bytes[4]; } both;
    u32 words[2] = {0x01020304u, 5};
    both.whole = a;
    both.half[1] += (s16)b;
    both.bytes[0] ^= 0x55;
    return both.whole + ((u8 *)words)[b & 3] + ((u16 *)words)[a & 1];
}
static int by_weight(const void *a, const void *b)
{
    const Card *x = a, *y = b;
    return x->weight != y->weight ? y->weight - x->weight : x->id - y->id;
}
static int rising(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return x < y ? -1 : x > y;
}
static s32 sorting(s32 a, s32 b)
{
    Card cards[6], kept[6];
    int numbers[5], i, sum = 0;
    static int counts[2][3];
    for (i = 0; i < 6; i++) cards[i] = make(a * i + b & 31);
    memcpy(kept, cards, sizeof kept);
    qsort(cards, 6, sizeof cards[0], by_weight);
    for (i = 0; i < 5; i++) numbers[i] = (a >> i * 3) - (b >> i);
    qsort(numbers + 1, 4, sizeof(int), rising);
    memcpy(&kept[1], cards, 2 * sizeof(Card));
    counts[a & 1][b & 1] += 5;
    if ((a & 7) == 3) memset(counts, 0, sizeof counts);
    for (i = 0; i < 6; i++) sum = sum * 7 + cards[i].id * 3 + kept[i].weight;
    for (i = 0; i < 5; i++) sum = sum * 5 ^ numbers[i];
    memset(cards, 0, sizeof cards);
    return sum + counts[a & 1][b & 1] + cards[2].id;
}

s32 Pieces_Memory(s32 which, s32 a, s32 b)
{
    static s32 (*const pieces[])(s32, s32) = {copies, pointers, walking, swapping, allocated, functions, blocks, nested, game_records, game_pointers,
                                              game_bits, game_copies, written, sorting, overlaid};
    return which >= 0 && which < (s32)(sizeof pieces / sizeof pieces[0]) ? pieces[which](a, b) : -1;
}
