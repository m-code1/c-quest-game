// Fights against the guardians. A guardian is the first bug of its arena: weapons hit it like any other bug.
// Every phase starts with a shield. It only falls when you solve a challenge at the terminal with light, so nobody wins without C
#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { SLIME, OGRE, LOOPER, DRAGON, KING };
static const int FRIENDS = 2;                  // edit me: most bugs that help a guardian at the same time
static const float STUN = 4, STUN_CLEAN = 6;   // seconds of double damage after a shield breaks (without a mistake: longer)
static int who(void) { return G.level - LEVEL_COUNT; }
static const Guardian *me(void) { return &GUARDIANS[who()]; }
static float mix(float a, float b, float k) { return a + (b - a) * k; }
static float frand(float a, float b) { return a + (b - a) * GetRandomValue(0, 1000) / 1000.f; }
static double pace(void) { return (1 - .1 * G.boss.phase) * (G.boss.shield ? 1.3 : 1); }                 // faster in later phases, slower while you look for the terminal

// ---------- entering ----------
bool guardian_open(int n) { return n < FIGHTS - 1 ? S.done[n] : S.done[n] && (S.me.cores & 15) == 15; }
const char *guardian_need(int n) {
    if (!S.done[n]) return TextFormat("Finish world %d to fight the %s.", n + 1, GUARDIANS[n].name);
    int left = 4 - bits(S.me.cores & 15); return TextFormat("Win back %d more core%s to face the Null King.", left, left == 1 ? "" : "s");
}
const LevelDef *arena_level(int n) {           // the colors of its world, with another map
    static LevelDef a; static char rows[11][MAP_W + 1], sub[60]; const Guardian *g = &GUARDIANS[n]; a = LEVELS[n];
    a.name = g->name; snprintf(sub, sizeof sub, "Guardian of the %s", g->core); a.sub = sub; a.intro = g->intro; a.cross = 2; a.rows = 11; a.nfog = a.nbugs = 0; a.needs = a.powers = "...."; a.chests = "";
    int c = n == 0 ? 0 : 2; for (int i = 0; i < 2; i++) a.floor[0][i] = LEVELS[n].floor[c][i];
    a.wall[0] = LEVELS[n].wall[c]; a.detail[0] = LEVELS[n].detail[c]; a.particle[0] = LEVELS[n].particle[c];
    for (int y = 0; y < 11; y++) { snprintf(rows[y], sizeof rows[y], "%s", g->map[y]); a.map[y] = rows[y]; char *p = strchr(rows[y], 'P'); if (p) { a.sx = p - rows[y]; a.sy = y; *p = '.'; } }
    return &a;
}
static void place(void) { Bug *b = &G.bugs[0]; b->rx = who() == LOOPER ? 3 : 10; b->ry = 2; b->x = b->hx = b->rx; b->y = b->hy = b->ry; G.boss.act = 0; G.boss.until = G.clock + 1.6; G.boss.angle = 0; }
static void clear_attacks(void) { memset(G.danger, 0, sizeof G.danger); memset(G.shots, 0, sizeof G.shots); }
static void raise_shield(void) {               // and switch on the light of a terminal, not the one next to you
    static const int T[4][2] = {{2, 2}, {17, 2}, {2, 8}, {17, 8}}; Boss *o = &G.boss; int last = o->lamp; o->shield = true;
    for (int k = 0; k < 50; k++) { o->lamp = GetRandomValue(0, 3); if (o->lamp != last && abs(T[o->lamp][0] - G.px) + abs(T[o->lamp][1] - G.py) > 6) break; }
}
void start_arena(int n) {
    load_level(LEVEL_COUNT + n); const Guardian *g = &GUARDIANS[n]; S.steps[G.level][0] = 0;
    G.arena = true; G.nbugs = 1; G.bugs[0] = (Bug){.dir = 1, .on = true, .hp = g->hp * g->phases, .maxhp = g->hp * g->phases, .boss = true, .hitAt = -1, .guardian = true};
    G.boss.lamp = -1; G.boss.turn = 1; raise_shield(); place(); G.hearts = max_hearts(); G.cpx = G.px; G.cpy = G.py; save_write();
}
void boss_retry(void) {                        // you fell: the shields that you broke stay broken
    const Guardian *g = me(); Bug *b = &G.bugs[0]; clear_attacks(); G.nbugs = 1; b->hp = g->hp * (g->phases - G.boss.phase); b->dead = false; place(); G.boss.until = G.clock + 2.5;
    G.hearts = max_hearts(); G.px = G.lv->sx; G.py = G.lv->sy; G.rx = G.px; G.ry = G.py; G.inv = G.clock + 2.5;
    say(TextFormat("Out of hearts! The %s heals, but every shield you broke stays broken.", g->name));
}

// ---------- the shield ----------
void boss_terminal(int n) {
    Boss *o = &G.boss; if (!o->shield) { say("The shield is down. Attack!"); return; }
    if (n != o->lamp) { sfx(SFX_WRONG); say("This terminal is dark. Find the one with light!"); return; }
    static const Quest *q; static int asked = -1, topic; int id = G.level * 100 + o->phase * 10 + o->round;               // the same question until it is solved
    if (id != asked || !q) {
        asked = id; bool king = who() == KING; topic = king ? o->phase * 4 + GetRandomValue(0, 3) : who() * 4 + (o->phase + o->round) % 4;
        q = make_task(topic, king ? GetRandomValue(1, 2) : (o->phase + o->round) % 3, 1);
    }
    open_task(q, TASK_SHIELD, topic);
}
void boss_shield_down(void) {
    Boss *o = &G.boss; bool clean = !G.tries; o->shield = false; o->round = GetRandomValue(0, 9); o->stun = G.clock + (clean ? STUN_CLEAN : STUN); o->act = 0; o->until = o->stun + .5; clear_attacks(); sfx(SFX_GATE); G.shake = 10;
    Bug *b = &G.bugs[0]; for (int i = 0; i < 30; i++) add_spark(b->rx * TILE + 20, b->ry * TILE + 20, frand(-3, 3), frand(-3, 3));
    if (clean && G.hearts < max_hearts()) { G.hearts++; say("Your program works at the first try: one heart back, and the shield is down! Every hit counts double now."); }
    else say("Your program works: the shield is down! Every hit counts double for a moment.");
}
int boss_damage(Bug *b, int power) {
    Boss *o = &G.boss; if (!b->guardian) return power;
    if (!o->shield) return G.clock < o->stun ? power * 2 : power;
    if (G.clock - o->blocked > .4) { o->blocked = G.clock; sfx(SFX_PUSH); add_note(b->rx * TILE + 20, b->ry * TILE - 30, "Shield!", HEX(0x9fd0ff)); }
    return 0;
}
static void beaten(void) {
    int n = who(), secs = (int)G.clock; const Guardian *g = me(); G.boss.first = !(S.me.cores >> n & 1); int xp = G.boss.first ? g->xp : g->xp / 4, coins = G.boss.first ? g->coins : g->coins / 4;
    if (secs < 1) secs = 1;
    G.bugs[0].dead = true; clear_attacks(); G.toast[0] = 0; G.won = true; G.wonT0 = game_time(); S.me.cores |= 1 << n; if (!S.me.fights[n] || secs < S.me.fights[n]) S.me.fights[n] = secs;
    for (int i = 0; i < 60; i++) add_spark(G.bugs[0].rx * TILE + 20, G.bugs[0].ry * TILE + 20, frand(-5, 5), frand(-5, 5));
    sfx(SFX_WIN); G.shake = 16; gain(xp, coins); give_unlocked(true); check_badges(true); save_write();
}
static void call_bug(void) {                   // a small orange bug comes to help
    int alive = 0, k = -1; for (int i = 1; i <= FRIENDS; i++) { bool on = i < G.nbugs && !G.bugs[i].dead; alive += on; if (!on && k < 0) k = i; }
    if (alive >= FRIENDS || k < 0) return;
    int x = G.px < 10 ? 18 : 1, y = GetRandomValue(3, 7), hp = 10 + 2 * who(); if (G.nbugs <= k) G.nbugs = k + 1;
    G.bugs[k] = (Bug){.x = x, .y = y, .hx = x, .hy = y, .dir = 1, .rx = x, .ry = y, .type = BUG_CHASE, .axis = 'x', .speed = 560, .next = G.clock + .8, .on = true, .hp = hp, .maxhp = hp, .hitAt = -1};
}
void boss_was_hit(Bug *b) {                    // after the damage: is this phase over?
    const Guardian *g = me(); int left = g->phases - 1 - G.boss.phase, line = g->hp * left; if (b->hp > line) return;
    if (!left) { beaten(); return; }
    b->hp = line; G.boss.phase++; raise_shield(); G.boss.stun = 0; G.boss.act = 0; G.boss.until = G.clock + 1.2; sfx(SFX_ZAP); if (G.boss.phase > 1 || who() > OGRE) call_bug();
    say("A new shield! Look for the terminal with light and solve its challenge.");
}

// ---------- attacks ----------
static void burn(int x, int y, double at, double secs) {      // this tile hurts at `at`; until then it glows as a warning
    char c = tile_at(x, y); if (!c || c == '#' || c == 'T') return;
    for (int i = 0; i < MAX_DANGERS; i++) if (G.danger[i].end <= G.clock) { G.danger[i] = (Danger){x, y, G.clock, at, at + secs}; return; }
}
static void fire(float x, float y, float angle, float speed) {        // x, y in tiles, speed in tiles per second
    for (int i = 0; i < MAX_SHOTS; i++) if (!G.shots[i].alive) { G.shots[i] = (Shot){x * TILE + 20, y * TILE + 20, cosf(angle) * speed * TILE, sinf(angle) * speed * TILE, true}; return; }
}
static void ring(float x, float y, int n, float angle, float speed) { for (int i = 0; i < n; i++) fire(x, y, angle + i * 2 * PI / n, speed); sfx(SFX_SHOOT); }
static float aim(const Bug *b) { return atan2f(G.ry - b->ry, G.rx - b->rx); }

static void slime(Bug *b, float dt) {
    Boss *o = &G.boss; double c = G.clock; (void)dt;
    if (o->act == 0 && c > o->until) {         // jump to where you stand
        o->act = 1; o->t0 = c; o->until = c + 1.0 * pace(); o->fx = b->rx; o->fy = b->ry; o->tx = Clamp(G.px, 2, 17); o->ty = Clamp(G.py, 2, 8);
        for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) burn(o->tx + x, o->ty + y, o->until, .22);
    } else if (o->act == 1) {
        float k = fminf(1, (c - o->t0) / (o->until - o->t0)); b->rx = mix(o->fx, o->tx, k); b->ry = mix(o->fy, o->ty, k); if (k < 1) return;
        o->act = 0; o->until = c + 1.15 * pace(); G.shake = 9; sfx(SFX_PUSH); if (o->phase) ring(b->rx, b->ry, o->phase * 4, o->phase > 1 ? PI / 8 : PI / 4, 3.2f);
    }
}
static void ogre(Bug *b, float dt) {
    Boss *o = &G.boss; double c = G.clock; float dx = G.rx - b->rx, dy = G.ry - b->ry, step = 1.9f * dt;
    if (o->act == 0) {                         // walk until you are in front of it
        bool row = fabsf(dx) > fabsf(dy); float *p = row ? &b->ry : &b->rx, d = row ? dy : dx; *p += Clamp(d, -step, step);
        if (c > o->until && fabsf(d) < .6f) {
            b->rx = roundf(b->rx); b->ry = roundf(b->ry); o->act = 1; o->t0 = c + .95 * pace(); o->fx = b->rx; o->fy = b->ry; o->tx = row ? (dx > 0 ? 17 : 2) : b->rx; o->ty = row ? b->ry : (dy > 0 ? 8 : 2);
            int n = fabsf(o->tx - o->fx) + fabsf(o->ty - o->fy) + 1, sx = (o->tx > o->fx) - (o->tx < o->fx), sy = (o->ty > o->fy) - (o->ty < o->fy);
            for (int i = 1; i <= n; i++) for (int s = -1; s < 2; s++) burn(o->fx + sx * i + (row ? 0 : s), o->fy + sy * i + (row ? s : 0), o->t0 + i / 15., .14);      // one step farther than it can go: off by one
        }
    } else if (o->act == 1 && c > o->t0) {     // charge
        float len = fabsf(o->tx - o->fx) + fabsf(o->ty - o->fy), k = len ? fminf(1, (c - o->t0) * 15 / len) : 1; b->rx = mix(o->fx, o->tx, k); b->ry = mix(o->fy, o->ty, k); if (k < 1) return;
        o->act = 2; o->until = c + 1.3 * pace(); G.shake = 13; sfx(SFX_HIT); if (o->phase) ring(b->rx, b->ry, 4 + o->phase * 2, frand(0, 1), 3);
    } else if (o->act == 2 && c > o->until) { o->act = 0; o->until = c + 1.1 * pace(); }       // dizzy, then again
}
static void looper(Bug *b, float dt) {
    Boss *o = &G.boss; double c = G.clock; const float W = 13, H = 6, L = 2 * (W + H); o->fx = fmodf(o->fx + o->turn * (3.6f + .8f * o->phase) * dt + L, L); float s = o->fx;      // along the edge, around and around
    if (s < W) { b->rx = 3 + s; b->ry = 2; } else if (s < W + H) { b->rx = 3 + W; b->ry = 2 + s - W; } else if (s < 2 * W + H) { b->rx = 3 + W - (s - W - H); b->ry = 2 + H; } else { b->rx = 3; b->ry = 2 + H - (s - 2 * W - H); }
    if (c < o->until) return;
    o->until = c + 1.15 * pace(); o->angle += .55f; o->act = (o->act + 1) % 4;
    if (o->act == 3) { for (int i = -1; i < 2; i++) fire(b->rx, b->ry, aim(b) + i * .28f, 4.2f); sfx(SFX_SHOOT); } else ring(b->rx, b->ry, 5 + o->phase, o->angle, 2.7f);
}
static void dragon(Bug *b, float dt) {
    Boss *o = &G.boss; double c = G.clock; float step = 2.8f * dt; b->rx = Clamp(b->rx + Clamp(G.rx - b->rx, -step, step), 3, 16); b->ry = 2 + sinf(c * 2) * .25f;
    if (c < o->until) return;
    o->until = c + 1.9 * pace(); o->act = (o->act + 1) % 2;
    if (o->act) { int gap = o->phase > 1 ? 3 : 4, side = GetRandomValue(0, 1) ? 1 : -1; for (int i = -2; i <= 2; i++) if (o->phase || abs(i) < 2) { int x = G.px + i * gap * side; for (int y = 1; y < 10; y++) burn(x, y, c + .95 * pace() + y * .02, .5); } sfx(SFX_ZAP); }
    else { int n = 2 + o->phase; for (int i = -n; i <= n; i++) fire(b->rx, b->ry + .8f, aim(b) + i * .3f, 3.8f); sfx(SFX_SHOOT); }
}
static void king(Bug *b, float dt) {
    static const int SPOT[6][2] = {{10, 2}, {5, 2}, {15, 2}, {4, 8}, {15, 8}, {10, 5}}; Boss *o = &G.boss; double c = G.clock; (void)dt; if (c < o->until) return;
    if (o->act == 0) {                         // gone, and somewhere else
        for (int k = 0; k < 30; k++) { int i = GetRandomValue(0, 5); o->tx = SPOT[i][0]; o->ty = SPOT[i][1]; if (hypotf(o->tx - G.px, o->ty - G.py) > 4 && o->tx != b->rx) break; }
        for (int i = 0; i < 14; i++) add_spark(b->rx * TILE + 20, b->ry * TILE + 20, frand(-2, 2), frand(-2, 2));
        b->rx = o->tx; b->ry = o->ty; o->t0 = c; o->act = 1; o->until = c + .55 * pace(); return;
    }
    o->act = 0; int trick = o->turn++ % 4; o->until = c + 1.5 * pace();
    if (trick == 0) ring(b->rx, b->ry, 9 + o->phase, frand(0, 1), 2.9f);
    else if (trick == 1) { int odd = (G.px + G.py) % 2; for (int y = 1; y < 10; y++) for (int x = 1; x < 19; x++) if ((x + y) % 2 == odd) burn(x, y, c + 1.0, .4); o->until = c + 1.7; sfx(SFX_ZAP); }        // half of the floor points at nothing
    else if (trick == 2) { for (int i = -2; i <= 2; i++) fire(b->rx, b->ry, aim(b) + i * .2f, 4.4f); sfx(SFX_SHOOT); if (o->phase > 1) call_bug(); }
    else { for (int i = 1; i < 19; i++) burn(i, G.py, c + .9, .5); for (int i = 1; i < 10; i++) if (i != G.py) burn(G.px, i, c + .9, .5); if (o->phase > 2) ring(b->rx, b->ry, 6, frand(0, 1), 2.6f); sfx(SFX_ZAP); }
}
void update_boss(float dt) {
    if (!G.arena || G.won) return;
    double c = G.clock; Bug *b = &G.bugs[0];
    for (int i = 0; i < MAX_SHOTS; i++) {
        Shot *s = &G.shots[i]; if (!s->alive) continue;
        s->x += s->vx * dt; s->y += s->vy * dt; char t = tile_at((int)floorf(s->x / TILE), (int)floorf(s->y / TILE)); if (!t || t == '#' || t == 'T') { s->alive = false; continue; }
        if (c > G.inv && hypotf(s->x - (G.rx * TILE + 20), s->y - (G.ry * TILE + 20)) < 19) { s->alive = false; hurt("Hit! -1 heart. Watch the gaps between the shots."); if (G.inv < c) G.inv = c + .4; }
    }
    for (int i = 0; i < MAX_DANGERS; i++) { const Danger *d = &G.danger[i]; if (c >= d->at && c < d->end && d->x == G.px && d->y == G.py && c > G.inv) hurt("Too late! -1 heart. Leave the red floor before it flashes."); }
    if (b->dead || c < G.frozen) return;
    if (c < G.boss.stun) return;               // the shield just broke: it neither moves nor bites
    switch (who()) { case SLIME: slime(b, dt); break; case OGRE: ogre(b, dt); break; case LOOPER: looper(b, dt); break; case DRAGON: dragon(b, dt); break; default: king(b, dt); }
    bool up = who() == SLIME && G.boss.act == 1 && (c - G.boss.t0) / (G.boss.until - G.boss.t0) < .85; if (up || hypotf(b->rx - G.rx, b->ry - G.ry) > 1.1f) return;
    if (c < G.wall) { if (game_time() - b->hitAt > .5) hit_bug(b, my_stats().power, false, game_time()); }
    else if (c > G.inv) hurt("Too close! -1 heart.");
}
const char *boss_objective(void) { return G.won ? "Victory!" : G.boss.shield ? "Solve the terminal with light" : G.clock < G.boss.stun ? "Strike now: double damage!" : "Attack!"; }

// ---------- drawing ----------
static const Color GOLD_ = {255, 213, 74, 255}, SOFT_ = {185, 180, 208, 255};
void draw_core(float x, float y, float r, int n, double t) {  // n: which guardian had it
    static const unsigned c[FIGHTS] = {0x4cd08a, 0x6fb3ff, 0xc07aff, 0xff8a3a, 0xffd54a}; Color k = HEX(c[n]);
    glow(x, y, r * 2.4f, k, .45f + .12f * sinf(t * 3 + n)); DrawPoly((Vector2){x, y}, 6, r, 30, k); DrawPoly((Vector2){x, y}, 6, r * .62f, 30, Fade(BLACK, .35f)); DrawPoly((Vector2){x, y}, 6, r * .4f, 30, Fade(WHITE, .85f));
}
void draw_guardian(int n, float cx, float feet, float s, double t, Color tint) {
    const Guardian *g = &GUARDIANS[n]; int w = g->half * 2; float x0 = cx - w * s / 2, y0 = feet - g->rows * s;
    for (int j = 0; j < g->rows; j++) for (int i = 0; i < w; i++) {
        bool right = i >= g->half; char c = g->art[j][right ? w - 1 - i : i]; if (c == '.') continue;
        if (right && c == '2') c = '1';                       // the light comes from the left
        if (fmod(t + n, 4) < .14 && c == 'e' && n != KING) c = '3';
        Color k = c == 'o' ? HEX(0x0d0718) : c == '1' ? HEX(g->color[0]) : c == '2' ? HEX(g->color[1]) : c == '3' ? HEX(g->color[2]) : c == 'w' ? WHITE : c == 'e' ? HEX(0x0a0a14) : c == 'r' ? HEX(0xe5304d) : HEX(0xffd54a);
        if (tint.a) k = tint;
        DrawRectangleRec((Rectangle){x0 + i * s, y0 + j * s, s + .3f, s + .3f}, k);
    }
    if (n == SLIME && !tint.a) { Color k = HEX(0xf4ffe8); DrawRectangleRec((Rectangle){cx - s, y0 + 8.6f * s, 2 * s, 2 * s}, k); DrawRectangleRec((Rectangle){cx - s, y0 + 11.6f * s, 2 * s, 2 * s}, k); DrawRectangleRec((Rectangle){cx - s, y0 + 13.6f * s, s, s}, k); }       // its missing semicolon
}
void draw_boss(const Bug *b, double t) {
    if (b->dead) return;
    const Guardian *g = me(); const Boss *o = &G.boss; double c = G.clock; float x = b->rx * TILE + 20, y = b->ry * TILE + 20, s = g->scale, up = 0, h = g->rows * s; bool stun = c < o->stun, ice = c < G.frozen;
    if (who() == SLIME && o->act == 1) { float k = Clamp((c - o->t0) / (o->until - o->t0), 0, 1); up = sinf(k * PI) * 70; } else if (who() >= LOOPER) up = 6 + sinf(t * 3) * 4;
    if (who() == OGRE && o->act == 1 && c < o->t0) x += sinf(t * 60) * 2;                      // shakes before it runs
    DrawEllipse(x, y + 30, 34 - up * .15f, 9, Fade(BLACK, .35f)); glow(x, y, 70, HEX(g->color[0]), .3f);
    float feet = y + 34 - up + (stun ? 0 : sinf(t * 5) * 1.5f); Color tint = t - b->hitAt < .1 ? WHITE : ice ? HEX(0x9fdcf5) : BLANK; if (who() == KING && c - o->t0 < .3 && o->act == 1) tint = HEX(0x8f9ad6);
    draw_guardian(who(), x, feet, s, ice || stun ? 0 : t, tint);
    if (stun) for (int i = 0; i < 4; i++) { float a = t * 5 + i * PI / 2; draw_star(x + cosf(a) * 30, feet - h - 4 + sinf(a) * 7, 6, HEX(0xffd54a)); }
    if (o->shield) { float r = h * .5f + 16, my = feet - h / 2; glow(x, my, r + 16, HEX(0x7fb4ff), .3f); DrawPolyLinesEx((Vector2){x, my}, 8, r + sinf(t * 6) * 2, 22.5f + t * 12, 3, Fade(HEX(0xbfe0ff), .85f)); DrawPoly((Vector2){x, my}, 8, r, 22.5f + t * 12, Fade(HEX(0x7fb4ff), .13f)); }
}
void draw_dangers(double t) {
    double c = G.clock;
    for (int i = 0; i < MAX_DANGERS; i++) {
        const Danger *d = &G.danger[i]; if (c >= d->end || d->end <= 0) continue; float X = d->x * TILE, Y = d->y * TILE;
        if (c >= d->at) { DrawRectangle(X + 1, Y + 1, 38, 38, HEX(0xff7a2a)); DrawRectangle(X + 7, Y + 7, 26, 26, HEX(0xffe08a)); continue; }
        float k = (c - d->from) / (d->at - d->from), a = .22f + .25f * k + (k > .6f && (int)(t * 14) % 2 ? .18f : 0); DrawRectangle(X + 1, Y + 1, 38, 38, Fade(HEX(0xff3b3b), a)); DrawRectangleLinesEx((Rectangle){X + 2, Y + 2, 36, 36}, 2, Fade(HEX(0xff8a7a), .35f + .5f * k));
    }
}
void draw_shots(double t) {
    unsigned c = me()->color[1]; for (int i = 0; i < MAX_SHOTS; i++) { const Shot *s = &G.shots[i]; if (!s->alive) continue; glow(s->x, s->y, 20, HEX(0xff5a6e), .7f); DrawRectanglePro((Rectangle){s->x, s->y, 15, 15}, (Vector2){7.5f, 7.5f}, t * 260, HEX(0x0d0718)); DrawRectanglePro((Rectangle){s->x, s->y, 11, 11}, (Vector2){5.5f, 5.5f}, t * 260, HEX(0xff5a6e)); DrawRectanglePro((Rectangle){s->x, s->y, 5, 5}, (Vector2){2.5f, 2.5f}, t * 260, HEX(c)); }
}
void draw_arena_terminal(float X, float Y, int n, double t) {
    bool on = G.boss.shield && n == G.boss.lamp && !G.won; if (on) { glow(X + 20, Y + 18, 58, HEX(0x4cff9a), .5f + .2f * sinf(t * 5)); float y = Y - 16 + sinf(t * 5) * 4; DrawTriangle((Vector2){X + 11, y}, (Vector2){X + 20, y + 11}, (Vector2){X + 29, y}, HEX(0x4cff9a)); }
    DrawRectangle(X + 5, Y + 26, 30, 10, HEX(0x222a38)); DrawRectangle(X + 7, Y + 6, 26, 24, HEX(0x2f3a4d)); DrawRectangle(X + 10, Y + 9, 20, 17, HEX(0x06120c));
    if (on) ui_text("C>", X + 12, Y + 12, 11, HEX(0x4cff9a)); else DrawRectangle(X + 18, Y + 16, 4, 3, HEX(0x3a4a42));
}
void draw_boss_bar(double t) {
    const Guardian *g = me(); const Bug *b = &G.bugs[0]; float w = 380, x = VIEW_W / 2 - w / 2, y = 423, k = (float)(b->dead ? 0 : b->hp) / b->maxhp; bool sh = G.boss.shield; if (G.titleOn || G.won) return;
    DrawRectangleRounded((Rectangle){x - 10, 404, w + 20, 33}, .3f, 6, Fade((Color){5, 6, 13, 255}, .8f)); center_bold(g->name, VIEW_W / 2, 406, 12, HEX(0xffe28c));
    DrawRectangle(x, y, w, 9, HEX(0x2b3042)); DrawRectangleRec((Rectangle){x, y, w * k, 9}, sh ? HEX(0x7fb4ff) : t - b->hitAt < .12 ? WHITE : HEX(0xff5a6e)); for (int i = 1; i < g->phases; i++) DrawRectangle(x + w * i / g->phases - 1, y - 1, 3, 11, HEX(0x05060d));
}
void draw_victory(double t) {                  // the card after a fight
    const Guardian *g = me(); double age = t - G.wonT0; float k = ease_out(progress(age - .9, .5f)); int mid = VIEW_W / 2, n = who(); Rectangle r = {190, 74 + 30 * (1 - k), 420, 292};
    DrawRectangle(0, 0, VIEW_W, VIEW_H, Fade((Color){5, 6, 13, 255}, .62f * k)); if (k <= 0) return;
    DrawRectangleRounded(r, .07f, 8, Fade((Color){30, 34, 43, 255}, k)); DrawRectangleRoundedLinesEx(r, .07f, 8, 2, Fade(GOLD_, k));
    center_letters("GUARDIAN DEFEATED!", mid, r.y + 16, 25, GOLD_, age - 1.1, 0); if (k > .9f) draw_core(mid, r.y + 92 + sinf(t * 2) * 3, 24, n, t);
    center_bold(G.boss.first ? g->core : g->name, mid, r.y + 134, 18, Fade(WHITE, k)); center_text(G.boss.first ? TextFormat("The core is yours: %s, for ever.", g->gives) : "You have its core already, but a win is a win.", mid, r.y + 160, 14, Fade(HEX(0x4cd08a), k));
    int s = (int)G.clock, b = S.me.fights[n]; center_text(TextFormat("Time %d:%02d      Best %d:%02d", s / 60, s % 60, b / 60, b % 60), mid, r.y + 186, 14, Fade(WHITE, k));
    center_text(TextFormat("Earned: %d XP and %d coins", G.gotXp, G.gotCoins), mid, r.y + 208, 14, Fade(HEX(0xffe28c), k));
    center_text("[Enter] or tap: go on      [R] Fight again", mid, r.y + 252, 13, Fade(SOFT_, k));
}
