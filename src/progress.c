// Scores, stars, achievements, and which challenge each terminal asks. The rest of the game only calls on_event
#include "game.h"
#include <stdio.h>

// edit me: finishing a world with this many mistakes or fewer earns the second star
enum { FEW_MISTAKES = 2 };

int bits(int v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
int star_count(int n) { return bits(S.stars[n]); }
int completion(int n) {                        // finishing 40, twelve challenges 4 each, three gems 4 each
    int k = bits(S.gems[n]); for (int i = 0; i < 4; i++) k += bits(S.known[n][i]);
    return (S.done[n] ? 40 : 0) + 4 * k;
}

// ---------- which challenge comes when ----------
static void bug_powers_bridge(int n, int i) {  // the bridge always runs on a repaired program: put "find the bug" second
    int *o = S.order[n][i]; if (LEVELS[n].powers[i] != '=') return;
    for (int k = 0; k < 3; k++) if (o[k] == FIND_BUG) { o[k] = o[1]; o[1] = FIND_BUG; return; }
}
void first_order(int n) { for (int i = 0; i < 4; i++) { for (int k = 0; k < 3; k++) S.order[n][i][k] = (i + k) % 3; bug_powers_bridge(n, i); } }
void new_run(int n) {
    S.keys[n] = S.time[n] = S.mistakes[n] = 0;
    for (int i = 0; i < 4; i++) {
        int *o = S.order[n][i], last = o[0]; S.steps[n][i] = 0;
        for (int k = 2; k > 0; k--) { int j = GetRandomValue(0, k), x = o[k]; o[k] = o[j]; o[j] = x; }     // shuffle
        for (int pass = 0; pass < 2; pass++) for (int k = 0; k < 2; k++) {                                // then: not solved yet first, last time's question last
            int a = (S.known[n][i] >> o[k] & 1) * 2 + (o[k] == last), b = (S.known[n][i] >> o[k + 1] & 1) * 2 + (o[k + 1] == last);
            if (a > b) { int x = o[k]; o[k] = o[k + 1]; o[k + 1] = x; }
        }
        bug_powers_bridge(n, i);
    }
}

// ---------- achievements ----------
const Badge BADGES[] = {
    {"First steps", "Solve your first challenge"},     {"Code reader", "Predict the output 10 times"},
    {"Code writer", "Write code for 10 challenges"},   {"Debugger", "Find the bug in 10 programs"},
    {"Explorer", "Find a hidden passage"},             {"Treasure hunter", "Find all 3 gems of a world"},
    {"Flawless", "Finish a world without a mistake"},  {"Exterminator", "Defeat 50 bugs"},
    {"Graduate", "Finish all five worlds"},            {"C master", "Solve all 60 challenges"},
    {"Core keeper", "Defeat your first guardian"},     {"Hero of C", "Defeat the Null King"},
    {"Scholar", "Master 5 topics with practice"},      {"Master smith", "Forge an item to +3"},
};
const int BADGE_COUNT = sizeof BADGES / sizeof BADGES[0];
static void earn(int b, bool yes, bool announce) {
    if (!yes || S.badges >> b & 1) return;
    S.badges |= 1 << b; if (!announce) return;
    G.badge = b + 1; news(TextFormat("Achievement: %s", BADGES[b].name), BADGES[b].how, 0); sfx(SFX_CORRECT); hero_badge(); give_unlocked(true);
}
void check_badges(bool announce) {
    int kind[3] = {0}, done = 0, all = 0, flawless = 0;
    for (int n = 0; n < LEVEL_COUNT; n++) {
        for (int i = 0; i < 4; i++) for (int k = 0; k < 3; k++) kind[k] += S.known[n][i] >> k & 1;
        done += S.done[n]; all |= S.gems[n] == (1 << GEMS) - 1; flawless |= S.done[n] && !S.fewest[n];
    }
    int sum = kind[0] + kind[1] + kind[2];
    earn(0, sum > 0, announce); earn(1, kind[0] >= 10, announce); earn(2, kind[1] >= 10, announce); earn(3, kind[2] >= 10, announce);
    earn(5, all, announce); earn(6, flawless, announce); earn(7, S.kills >= 50, announce); earn(8, done == LEVEL_COUNT, announce);
    earn(9, sum == LEVEL_COUNT * 12, announce); earn(10, S.me.cores, announce); earn(11, S.me.cores >> 4 & 1, announce); earn(12, mastered_total() >= 5, announce);
    bool best = false; for (int id = 0; id < MAX_ID; id++) best |= S.me.plus[id] >= MAX_PLUS; earn(13, best, announce);
}

// ---------- what finishing worlds gives: a new color for the companion chip ----------
Color reward_color(void) {
    static const unsigned c[] = {0x6ee7ff, 0x8aff7a, 0xb99bff, 0xff7ad9, 0xffa04d, 0xffd54a};
    int n = 0; while (n < LEVEL_COUNT && n < 5 && S.done[n]) n++;
    return HEX(c[n]);
}

// ---------- a finished run ----------
static void finish(void) {
    int n = G.level, extra = 0, secs = (int)G.clock; Result *r = &G.result;
    for (int i = 0; i < 4; i++) extra += S.steps[n][i] > 1 ? S.steps[n][i] - 1 : 0;
    r->time = G.clock; r->mistakes = S.mistakes[n]; r->gems = bits(S.gems[n]);
    r->stars = 1 | (r->mistakes <= FEW_MISTAKES ? 2 : 0) | (r->gems == GEMS ? 4 : 0);
    r->score = 1000 + (secs < 300 ? (300 - secs) * 2 : 0) + (r->mistakes < 5 ? (5 - r->mistakes) * 100 : 0) + r->gems * 150 + extra * 100;
    r->best = r->score > S.score[n]; r->reward = !S.done[n];
    r->newstars = bits(r->stars & ~S.stars[n]); S.done[n] = true; S.stars[n] |= r->stars;
    if (r->best) S.score[n] = r->score;
    if (!S.best[n] || secs < S.best[n]) S.best[n] = secs > 0 ? secs : 1;
    if (S.fewest[n] < 0 || r->mistakes < S.fewest[n]) S.fewest[n] = r->mistakes;
    new_run(n); S.level = n == LEVEL_COUNT - 1 ? 0 : n + 1;
    if (S.unlocked < S.level + 1) S.unlocked = S.level + 1;
}
void on_event(Event e) {
    if (e == EV_MISTAKE) S.mistakes[G.level]++;
    if (e == EV_KILL) S.kills++;
    if (e == EV_SECRET) earn(4, true, true);
    if (e == EV_FINISH) finish(); else S.time[G.level] = (int)G.clock;
    hero_event(e); check_badges(true);
    if (e != EV_KILL) save_write();
}
