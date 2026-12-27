// Knowing C makes you strong: topics and their ranks, the level limit, practice tasks and the forge.
// The lessons and the tasks themselves: data_lessons.c
#include "game.h"
#include "minic.h"
#include <stdio.h>
#include <string.h>

// edit me: what forging adds (+0, +1, +2, +3), and what it costs ({for every item, more for each step of rarity})
const int FORGE_POWER[MAX_PLUS + 1] = {0, 2, 4, 7}, FORGE_DEFENSE[MAX_PLUS + 1] = {0, 3, 6, 10};
static const int COST[MAX_PLUS][2] = {{40, 20}, {100, 40}, {200, 60}};
static const int FORGE_KINDS[MAX_PLUS][3] = {{WRITE_CODE}, {READ_CODE, FIND_BUG}, {READ_CODE, WRITE_CODE, FIND_BUG}};       // +1 needs one task, +2 two, +3 three
static const int PAY[3][2] = {{10, 4}, {14, 5}, {14, 5}}, SHIELD_PAY[2] = {20, 5};                 // experience and coins for each kind of task

// ---------- what you know ----------
int topic_rank(int t) { int r = bits(S.known[t / 4][t % 4] & 7); return r == 3 && S.me.trained[t] >= TO_MASTER ? 4 : r; }
bool topic_open(int t) { return t / 4 < S.unlocked; }
int ranks_total(void) { int n = 0; for (int t = 0; t < TOPIC_COUNT; t++) n += topic_rank(t); return n; }
int mastered_total(void) { int n = 0; for (int t = 0; t < TOPIC_COUNT; t++) n += topic_rank(t) == 4; return n; }
int solved_total(void) { int n = 0; for (int t = 0; t < TOPIC_COUNT; t++) n += bits(S.known[t / 4][t % 4] & 7); return n; }
int level_cap(void) {                          // 5 at the start, 20 with all 60 challenges, 25 with every topic mastered
    int cap = 5 + solved_total() / 4 + mastered_total() / 4; if (cap < S.me.floor) cap = S.me.floor;
    return cap < MAX_HERO_LEVEL ? cap : MAX_HERO_LEVEL;
}
static void add_bonus(Bonus *sum, const Bonus *b, int times) { int *to = (int *)sum; const int *from = (const int *)b; for (size_t i = 0; i < sizeof *b / sizeof(int); i++) to[i] += from[i] * times; }
Bonus c_bonus(void) {
    Bonus sum = {0}; for (int t = 0; t < TOPIC_COUNT; t++) add_bonus(&sum, &TOPICS[t].per, topic_rank(t));
    for (int i = 0; i < FIGHTS; i++) if (S.me.cores >> i & 1) add_bonus(&sum, &GUARDIANS[i].bonus, 1);
    return sum;
}
const char *bonus_text(const Bonus *b, int k) {               // the first thing that it gives
    return b->hearts ? TextFormat("+%d heart%s", b->hearts * k, b->hearts * k == 1 ? "" : "s") : b->power ? TextFormat("+%d power", b->power * k) : b->defense ? TextFormat("+%d%% defense", b->defense * k) : b->crit ? TextFormat("+%d%% critical", b->crit * k)
        : b->speed ? TextFormat("+%d speed", b->speed * k) : b->range ? TextFormat("+%.1f range", b->range * k / (float)TILE) : b->haste ? TextFormat("+%d%% attacks", b->haste * k) : b->cool ? TextFormat("%d%% faster Q", b->cool * k)
        : b->xp ? TextFormat("+%d%% XP", b->xp * k) : TextFormat("+%d%% coins", b->coins * k);
}
const char *rank_goal(int t) {
    static const char *what[3] = {"read the code", "write the code", "find the bug"}; int have = S.known[t / 4][t % 4], n = 0; char list[60] = "";
    if (topic_rank(t) == 4) return "Mastered! You can always practice more.";
    if (!topic_open(t)) return TextFormat("Finish world %d to reach this topic.", t / 4);
    if ((have & 7) == 7) { int left = TO_MASTER - S.me.trained[t]; return TextFormat("Last rank: solve %d more practice task%s.", left, left == 1 ? "" : "s"); }
    for (int k = 0; k < 3; k++) if (!(have >> k & 1)) { if (!n) snprintf(list, sizeof list, "%s", what[k]); n++; }
    return TextFormat("Next rank: \"%s\" at terminal %d of world %d.", list, t % 4 + 1, t / 4 + 1);
}

// ---------- making a task out of a template ----------
typedef struct { char title[60], code[420], prompt[120], answer[80], hint1[200], hint2[200], why[320], input[40], also[4][80], tests[3][2][60]; Quest q; } Made;
static Made made[2];
static int num[4]; static const char *word[2];
static void fill(const char *in, char *out, int size, const char *result) {           // $a $b $c $d numbers, $w $v words, $= the answer
    int n = 0;
    for (; *in && n < size - 1; in++) {
        char c = in[0] == '$' ? in[1] : 0; const char *put = c >= 'a' && c <= 'd' ? TextFormat("%d", num[c - 'a']) : c == 'w' ? word[0] : c == 'v' ? word[1] : c == '=' ? result : NULL;
        if (!put) { out[n++] = *in; continue; }
        n += snprintf(out + n, size - n, "%s", put); if (n > size - 1) n = size - 1;
        in++;
    }
    out[n] = 0;
}
const Quest *make_task(int topic, int kind, int place) {
    const Task *t = NULL; int found = 0; for (int i = 0; i < TASK_COUNT; i++) if (TASKS[i].topic == topic && (int)TASKS[i].kind == kind && GetRandomValue(0, found++) == 0) t = &TASKS[i];
    Made *m = &made[place]; memset(m, 0, sizeof *m); Quest *q = &m->q;
    for (int i = 0; i < 4; i++) num[i] = GetRandomValue(t->lo[i], t->hi[i]);
    int w = GetRandomValue(0, WORD_COUNT - 1); word[0] = WORDS[w]; word[1] = WORDS[(w + GetRandomValue(1, WORD_COUNT - 1)) % WORD_COUNT];
    q->kind = t->kind; q->exact = kind != READ_CODE; q->line = t->line;
    fill(t->title, m->title, sizeof m->title, ""); fill(t->code, m->code, sizeof m->code, ""); fill(t->prompt, m->prompt, sizeof m->prompt, ""); q->title = m->title; q->code = m->code; q->prompt = m->prompt;
    if (t->input) { fill(t->input, m->input, sizeof m->input, ""); q->input = m->input; }
    if (t->answer) fill(t->answer, m->answer, sizeof m->answer, "");
    else { RunResult r = run_c(m->code, q->input); snprintf(m->answer, sizeof m->answer, "%.79s", r.out); size_t n = strlen(m->answer); while (n && (m->answer[n - 1] == ' ' || m->answer[n - 1] == '\n')) m->answer[--n] = 0; }
    q->answer = m->answer;
    fill(t->hint1, m->hint1, sizeof m->hint1, ""); fill(t->hint2, m->hint2, sizeof m->hint2, ""); fill(t->why, m->why, sizeof m->why, m->answer); q->hint1 = m->hint1; q->hint2 = m->hint2; q->why = m->why;
    for (int i = 0; i < 4 && t->also[i]; i++) { fill(t->also[i], m->also[i], sizeof m->also[i], ""); q->also[i] = m->also[i]; }
    for (int i = 0; i < 3 && t->tests[i].with; i++) {
        if (t->tests[i].find) { fill(t->tests[i].find, m->tests[i][0], sizeof m->tests[i][0], ""); q->tests[i].find = m->tests[i][0]; }
        fill(t->tests[i].with, m->tests[i][1], sizeof m->tests[i][1], ""); q->tests[i].with = m->tests[i][1];
    }
    return q;
}

// ---------- practice ----------
void open_practice(int topic) { open_task(make_task(topic, S.me.trained[topic] % 3, 0), TASK_PRACTICE, topic); }
void task_right(void) {
    int t = G.topic, kind = G.quest->kind, before = topic_rank(t); const int *pay = G.task == TASK_SHIELD ? SHIELD_PAY : PAY[kind]; G.paidXp = G.gotXp; G.paidCoins = G.gotCoins;
    G.counted = G.tries < 3 || G.task == TASK_SHIELD;         // after three misses the answer was shown: that one does not count
    if (G.counted) {
        int half = G.task != TASK_SHIELD && (G.tries || G.hint > 1 || before == 4) ? 2 : 1;       // help, or a topic you have mastered already: half
        if (S.me.trained[t] < 99) S.me.trained[t]++;
        S.me.tasks++;
        if (topic_rank(t) > before) { Bonus b = TOPICS[t].per; news(TextFormat("Topic mastered: %s", TOPICS[t].name), TextFormat("It gives you %s now", bonus_text(&b, 4)), 0); }
        gain(pay[0] / half, pay[1] / half); check_badges(true);
    }
    G.paidXp = G.gotXp - G.paidXp; G.paidCoins = G.gotCoins - G.paidCoins; save_write();
}

// ---------- the forge ----------
int forge_slot(const Gear *g) { Slot s = TYPES[g->type].slot; return s == WEAPON || s == ARMOR ? (int)s : -1; }
int forge_cost(const Gear *g) { int n = S.me.plus[g->id]; return n < MAX_PLUS ? COST[n][0] + g->rarity * COST[n][1] : 0; }
const char *plus_name(const Gear *g) { return S.me.plus[g->id] ? TextFormat("%s +%d", g->name, S.me.plus[g->id]) : g->name; }
const char *forge_stop(int slot) {
    const Gear *g = gear_by_id(S.me.gear[S.me.cls][slot]); if (!g) return "Nothing to forge";
    if (S.me.plus[g->id] >= MAX_PLUS) return "It cannot get any better";
    if (!solved_total()) return "Solve a terminal first";
    return S.me.coins < forge_cost(g) ? TextFormat("%d more coins needed", forge_cost(g) - S.me.coins) : NULL;
}
static int learned_topic(void) {               // a topic you have started; of three tries the one you practiced least
    int best = -1; for (int k = 0; k < 200; k++) { int t = GetRandomValue(0, TOPIC_COUNT - 1); if (!topic_rank(t)) continue; if (best < 0 || S.me.trained[t] < S.me.trained[best]) best = t; if (k > 60) break; }
    for (int t = 0; best < 0 && t < TOPIC_COUNT; t++) if (topic_rank(t)) best = t;
    return best < 0 ? 0 : best;
}
static void forge_task(void) { const Gear *g = gear_by_id(S.me.gear[S.me.cls][G.slot]); int t = learned_topic(); open_task(make_task(t, FORGE_KINDS[S.me.plus[g->id]][G.step], 0), TASK_FORGE, t); }
void open_forge(int slot) {
    if (forge_stop(slot)) return;
    const Gear *g = gear_by_id(S.me.gear[S.me.cls][slot]); G.slot = slot; G.step = 0; G.steps = S.me.plus[g->id] + 1; forge_task();
}
static void forge_done(void) {
    const Gear *g = gear_by_id(S.me.gear[S.me.cls][G.slot]); if (!g || forge_stop(G.slot)) return;
    S.me.coins -= forge_cost(g); S.me.plus[g->id]++; sfx(SFX_WIN); hero_said(TextFormat("Your %s is ready!", plus_name(g))); check_badges(true); save_write();
}
void close_task(bool solved) {                 // called when the question box closes
    TaskFor use = G.task; G.task = TASK_NONE;
    if (use == TASK_PRACTICE && solved && G.more) open_practice(G.topic);
    else if (use == TASK_FORGE) {
        if (!solved) hero_said("The fire goes out. You paid nothing.");
        else if (G.counted && ++G.step >= G.steps) forge_done();
        else if (G.more) forge_task(); else hero_said("The fire goes out. You paid nothing.");
    } else if (use == TASK_SHIELD && solved) boss_shield_down();
}
