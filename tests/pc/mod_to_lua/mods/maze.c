/* A maze: dug at random, solved breadth first from the cursor, drawn as a map. */
#include "pieces.h"
#include "pc/mods/modapi.h"
#include <string.h>
#define WIDE 15
#define HIGH 11
#define AT(x, y) ((y) * WIDE + (x))
typedef struct { s8 dx, dy; u16 button; char arrow; } Way;
static const Way ways[4] = {{0, -1, 0x10, '^'}, {1, 0, 0x20, '>'}, {0, 1, 0x40, 'v'}, {-1, 0, 0x80, '<'}};
static const MemoriesModHost *host;
static u8 maze[HIGH][WIDE];
static s16 distance[WIDE * HIGH];
static struct { int x, y; } player, goal;
static u32 seed = 77;
static u16 before;
static int moves, solved;

static u32 roll(u32 below) { seed = seed * 1103515245u + 12345u; return (seed >> 16) % below; }
static int inside(int x, int y) { return x > 0 && y > 0 && x < WIDE - 1 && y < HIGH - 1; }
static void dig(int x, int y)
{
    int order[4] = {0, 1, 2, 3}, i;
    maze[y][x] = 1;
    for (i = 3; i > 0; i--) {
        int j = roll(i + 1), t = order[i];
        order[i] = order[j];
        order[j] = t;
    }
    for (i = 0; i < 4; i++) {
        const Way *way = &ways[order[i]];
        int nx = x + way->dx * 2, ny = y + way->dy * 2;
        if (!inside(nx, ny) || maze[ny][nx]) continue;
        maze[y + way->dy][x + way->dx] = 1;
        dig(nx, ny);
    }
}
static int solve(int from)
{
    int queue[WIDE * HIGH], head = 0, tail = 0, i;
    memset(distance, -1, sizeof distance);
    distance[from] = 0;
    queue[tail++] = from;
    while (head < tail) {
        int at = queue[head++];
        for (i = 0; i < 4; i++) {
            int to = at + AT(ways[i].dx, ways[i].dy);
            if (!maze[to / WIDE][to % WIDE] || distance[to] >= 0) continue;
            distance[to] = distance[at] + 1;
            queue[tail++] = to;
        }
    }
    return distance[AT(player.x, player.y)];
}
static void begin(void)
{
    memset(maze, 0, sizeof maze);
    dig(1, 1);
    player.x = player.y = 1;
    goal.x = WIDE - 2, goal.y = HIGH - 2;
    host->log(host, "maze %d: %d steps", solved, solve(AT(goal.x, goal.y)));
}
static char hint(void)
{
    int here = distance[AT(player.x, player.y)], i;
    for (i = 0; i < 4; i++) {
        int to = AT(player.x + ways[i].dx, player.y + ways[i].dy);
        if (distance[to] >= 0 && distance[to] < here) return ways[i].arrow;
    }
    return '*';
}
static void frame(void)
{
    u16 held = host->pad(host, 0), pressed = held & ~before;
    const Way *way;
    before = held;
    for (way = ways; way != ways + 4; way++) {
        if (!(pressed & way->button) || !maze[player.y + way->dy][player.x + way->dx]) continue;
        player.x += way->dx, player.y += way->dy;
        moves++;
        break;
    }
    if (pressed & 0x4000) { char arrow = hint(); for (way = ways; way < &ways[4]; ++way) if (way->arrow == arrow) player.x += way->dx, player.y += way->dy; }
    if (player.x == goal.x && player.y == goal.y) solved++, begin();
}
static void overlay(void)
{
    char row[WIDE + 1];
    int x, y;
    for (y = 0; y < HIGH; y++) {
        for (x = 0; x < WIDE; x++) row[x] = !maze[y][x] ? '#' : x == player.x && y == player.y ? hint() : distance[AT(x, y)] % 5 ? '.' : ':';
        row[x] = '\0';
        host->draw_text(host, 10, 10 + y * 10, row, 0xFFFFFF, 1);
    }
    host->fill(host, 0, 230, moves % 320, 4, 0x00FF00, 255);
}
int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)
{
    host = from;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->overlay = overlay;
    begin();
    return 1;
}
