// my first mod!! shows a lucky number and counts the damage
// press SELECT to open, up and down to bet
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc/mods/modapi.h"

const MemoriesModHost *h;

int open = 0;
int oldpad = 0;
int coins = 100;
int bet = 10;
int lucky = 0;
int wins, loses;
int damageMe = 0;
int damageHim = 0;
int biggest = 0;
int time_ = 0;
int seconds = 0, minutes = 0;
char message[64] = "Welcome!";
int messageTime = 180;
int history[10];
int historyCount = 0;
float average = 0;
char names[5][12] = { "Yugi", "Kaiba", "Joey", "Tea", "Bakura" };
int who = 0;

void setMessage(char *text)
{
    strcpy(message, text);
    messageTime = 180;
}

void addHistory(int number)
{
    int i;
    if (historyCount == 10) {
        for (i = 0; i < 9; i++) {
            history[i] = history[i + 1];
        }
        historyCount = 9;
    }
    history[historyCount] = number;
    historyCount = historyCount + 1;
    int total = 0;
    for (i = 0; i < historyCount; i++)
        total = total + history[i];
    average = total / historyCount;
}

int isPressed(int pad, int button)
{
    if (pad & button) {
        if (!(oldpad & button)) {
            return 1;
        }
    }
    return 0;
}

void play()
{
    char text[64];
    lucky = rand() % 6 + 1;
    addHistory(lucky);
    if (lucky == 6) {
        coins += bet * 3;
        wins++;
        snprintf(text, 64, "%s wins %d coins!", names[who], bet * 3);
        setMessage(text);
    } else if (lucky >= 4) {
        coins = coins + bet;
        wins++;
        setMessage("You win!");
    } else {
        coins -= bet;
        loses++;
        snprintf(text, 64, "Lost %d... (%d%% of games)", bet, wins * 100 / (wins + loses));
        setMessage(text);
    }
    if (coins <= 0) {
        coins = 100;
        setMessage("Here, take 100 more");
    }
    if (bet > coins) bet = coins;
}

void onDamage(MemoriesModEvent *e)
{
    if (e->phase == MEMORIES_BEFORE) {
        if (coins > 200 && e->a == 0) {
            e->b = e->b / 2; // rich players are strong
        }
        return;
    }
    if (e->a == 0) damageMe += e->b;
    else damageHim += e->b;
    if (e->b > biggest) {
        biggest = e->b;
        setMessage("New record!");
    }
}

void frame()
{
    int pad = h->pad(h, 0);
    time_++;
    if (time_ == 60) {
        time_ = 0;
        seconds++;
        if (seconds == 60) { seconds = 0; minutes++; }
    }
    if (messageTime > 0) messageTime--;
    if (isPressed(pad, 0x0001)) open = !open;
    if (open == 1) {
        if (isPressed(pad, 0x0010)) bet += 5;
        if (isPressed(pad, 0x0040)) bet -= 5;
        if (bet < 5) bet = 5;
        if (bet > coins) bet = coins;
        if (isPressed(pad, 0x4000)) play();
        if (isPressed(pad, 0x0020)) { who++; if (who > 4) who = 0; }
        if (isPressed(pad, 0x0080)) { who--; if (who < 0) who = 4; }
    }
    oldpad = pad;
}

void overlay()
{
    char line[100];
    int i;
    if (open) {
        h->fill(h, 10, 10, 220, 150, 0x000040, 200);
        snprintf(line, 100, "Coins: %d   Bet: %d", coins, bet);
        h->draw_text(h, 20, 20, line, 0xFFFFFF, 1);
        snprintf(line, 100, "Last: %d  Average: %.2f", lucky, average);
        h->draw_text(h, 20, 40, line, 0xFFFF00, 1);
        snprintf(line, 100, "Time %02d:%02d.%d", minutes, seconds, time_ / 6);
        h->draw_text(h, 20, 60, line, 0xFFFFFF, 1);
        for (i = 0; i < historyCount; i++) {
            char c[2];
            c[0] = '0' + history[i];
            c[1] = 0;
            h->draw_text(h, 20 + i * 12, 80, c, history[i] > 3 ? 0x00FF00 : 0xFF0000, 1);
        }
        snprintf(line, 100, "%s: me %d, him %d, best %d", names[who], damageMe, damageHim, biggest);
        h->draw_text(h, 20, 100, line, 0xC0C0C0, 1);
    }
    if (messageTime > 0) {
        int w = h->text_width(h, message, 1);
        h->draw_text(h, 320 - w / 2, 440, message, 0xFFFFFF - messageTime * 256, 1);
    }
}

int MemoriesModInit(const MemoriesModHost *host, MemoriesMod *mod)
{
    h = host;
    mod->api = MEMORIES_MOD_API;
    mod->frame = frame;
    mod->overlay = overlay;
    h->subscribe(h, MEMORIES_EVENT_DAMAGE, 0, onDamage);
    h->log(h, "loaded, %d names", (int)(sizeof(names) / sizeof(names[0])));
    return 1;
}
