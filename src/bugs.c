// Bugs, the shots of every weapon, hits, sparkles and the numbers that float up
#include "game.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static float frand(void) { return GetRandomValue(0, 1000) / 1000.f; }
static float lerpk(float k, float dt) { return 1 - powf(1 - k, dt * 60); }   // frame-rate independent smoothing

// ---------- sparkles ----------
void add_spark(float x, float y, float vx, float vy) {
    for (int i = 0; i < MAX_SPARKS; i++) if (!G.sparks[i].alive) { G.sparks[i] = (Spark){x, y, vx, vy, 1, true}; return; }
}
void update_sparks(float dt) {
    for (int i = 0; i < MAX_SPARKS; i++) { Spark *s = &G.sparks[i]; if (!s->alive) continue;
        s->x += s->vx * dt * 60; s->y += s->vy * dt * 60; s->l -= .03f * dt * 60; if (s->l <= 0) s->alive = false; }
}
void draw_sparks(void) {
    for (int i = 0; i < MAX_SPARKS; i++) { Spark *s = &G.sparks[i]; if (s->alive) DrawRectangle((int)s->x, (int)s->y, 2, 2, Fade(HEX(0xcfeeff), s->l)); }
}

// ---------- numbers that float up ----------
void add_note(float x, float y, const char *text, Color c) {
    int k = 0; double t = game_time(); for (int i = 0; i < MAX_NOTES; i++) { if (G.notes[i].t0 < G.notes[k].t0) k = i; if (G.notes[i].text[0] && t - G.notes[i].t0 < .3 && fabsf(G.notes[i].x - x) < 30 && fabsf(G.notes[i].y - y) < 14) y -= 14; }
    G.notes[k] = (FloatText){x, y, "", c, t}; snprintf(G.notes[k].text, sizeof G.notes[k].text, "%s", text);
}
void draw_notes(double t) {
    for (int i = 0; i < MAX_NOTES; i++) {
        const FloatText *n = &G.notes[i]; float k = progress(t - n->t0, 1.1f); if (!n->text[0] || k >= 1) continue;
        float y = n->y - 26 * ease_out(k), a = 1 - ease_in(k); int w = ui_bold_width(n->text, 13), x = Clamp(n->x - w / 2, 2, VIEW_W - w - 2);
        if (y + G.camy < 36) y = 36 - G.camy;                  // not under the bar at the top
        ui_bold(n->text, x + 1, (int)y + 1, 13, Fade(BLACK, a * .7f)); ui_bold(n->text, x, (int)y, 13, Fade(n->c, a));
    }
}

// ---------- bugs ----------
void hit_bug(Bug *b, int power, bool crit, double t) {
    if (b->dead || (b->type == BUG_BLINK && !b->on)) return;   // ghosts are only hit while they are solid
    power = boss_damage(b, power); if (!power) return;         // the shield of a guardian
    sfx(SFX_HIT); b->hitAt = t; b->hp -= power; if (crit) S.me.crits++;
    add_note(b->rx * TILE + 20, b->ry * TILE - 8, TextFormat(crit ? "CRIT %d" : "%d", power), crit ? HEX(0xffd54a) : WHITE);
    if (b->guardian) boss_was_hit(b);
    else if (b->hp <= 0) { b->dead = true; b->rez = G.clock + 8; G.victim = b; on_event(EV_KILL); }
    if (G.shake < 7) G.shake = 7;
    G.flashC = HEX(0xd8f2ff); G.flashA = .3f;
    for (int s = 0; s < 18; s++) add_spark(b->rx * TILE + 20, b->ry * TILE + 20, (frand() - .5f) * 3, (frand() - .5f) * 3);
}
static void step_bug(Bug *b) {
    if (b->type == BUG_CHASE) {                                    // chasers follow you inside their room
        if (room_of(G.px, G.py) != room_of(b->x, b->y)) return;
        int dx = (G.px > b->x) - (G.px < b->x), dy = (G.py > b->y) - (G.py < b->y);
        int opt[2][2];
        if (abs(G.px - b->x) > abs(G.py - b->y)) { opt[0][0] = dx; opt[0][1] = 0; opt[1][0] = 0; opt[1][1] = dy; }
        else                                      { opt[0][0] = 0; opt[0][1] = dy; opt[1][0] = dx; opt[1][1] = 0; }
        for (int i = 0; i < 2; i++) {
            int ax = opt[i][0], ay = opt[i][1]; if (!ax && !ay) continue;
            if (floor_tile(b->x + ax, b->y + ay)) { b->x += ax; b->y += ay; break; }
        }
        return;
    }
    int *p = b->axis == 'x' ? &b->x : &b->y;                       // patrol back and forth
    int v = *p + b->dir;
    for (int i = 0; i < 2; i++) {                                  // turn around at the end, or when a crate is in the way
        if (v <= b->hi && v >= b->lo && (b->axis == 'x' ? floor_tile(v, b->y) : floor_tile(b->x, v))) { *p = v; break; }
        b->dir = -b->dir; v = *p + b->dir;
    }
    if (b->type == BUG_BLINK) b->on = !b->on;                      // ghost <-> solid
}

void update_bugs(double t, float dt) {                             // t: the world clock
    for (int i = 0; i < G.nbugs; i++) {                              // defeated bugs come back after 8 s, guards never do
        Bug *b = &G.bugs[i];
        if (b->dead && !b->guard && !G.arena && t > b->rez && hypotf(b->hx - G.px, b->hy - G.py) > 2.5f && floor_tile(b->hx, b->hy)) { b->dead = false; b->hp = b->maxhp; b->x = b->hx; b->y = b->hy; b->rx = b->hx; b->ry = b->hy; }
    }
    for (int i = 0; i < G.nbugs; i++) {
        Bug *b = &G.bugs[i]; if (b->dead || b->guardian) continue;             // guardians: boss.c
        if (t < G.frozen) continue;                            // frost flask: they neither walk nor bite
        if (t > b->next) { b->next = t + b->speed / 1000.0; if (t > G.inv || b->type != BUG_CHASE) step_bug(b); }
        b->rx += (b->x - b->rx) * lerpk(.2f, dt); b->ry += (b->y - b->ry) * lerpk(.2f, dt);
        bool touch = (b->type != BUG_BLINK || b->on) && hypotf(b->rx - G.rx, b->ry - G.ry) < (b->boss ? .9f : .6f);
        if (touch && t < G.wall) { if (game_time() - b->hitAt > .5) hit_bug(b, my_stats().power, false, game_time()); continue; }      // shield wall: they hurt themselves
        if (touch && t > G.inv) {
            hurt("A bug bit you! -1 heart. Back to the checkpoint."); return;
        }
    }
}

void draw_bug(const Bug *b, double t) {
    if (b->dead) return;
    if (b->guardian) { draw_boss(b, t); return; }
    double ms = t * 1000;
    float big = b->boss ? 7.5f : 5, X = b->rx * TILE + 20 - big * 4, Y = b->ry * TILE + 20 - big * 4 + sinf(ms / 120 + b->x) * 2;
    unsigned gc[4] = {0xe5484d, 0xb84dff, 0xff9f1c, 0x5ad1ff}, kc[4] = {0x5a1216, 0x3a1060, 0x5a3300, 0x0b3a55};
    float alpha = (b->type == BUG_BLINK && !b->on) ? .3f : 1; bool ice = G.clock < G.frozen;
    if (ice) ms = 0;
    shadow(b->rx * TILE, b->ry * TILE);
    if (b->guard) glow(b->rx * TILE + 20, b->ry * TILE + 20, 34, HEX(0xb84dff), .45f);
    if (b->type == BUG_CHASE && room_of(G.px, G.py) == room_of(b->x, b->y)) glow(X + 20, Y + 20, 26, HEX(0xff9f1c), .4f);
    int frame = ((int)(ms / (b->type == BUG_FAST ? 90 : 180))) % 2, flip = ((int)(ms / 700)) % 2;
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) {
        char c = BUG_FRAME[frame][j][flip ? 7 - i : i]; if (c == '.') continue;
        Color col = c == 'g' ? HEX(gc[b->type]) : c == 'w' ? WHITE : HEX(kc[b->type]);
        if (ice) col = c == 'k' ? HEX(0x2a6a9a) : HEX(c == 'w' ? 0xffffff : 0x9fdcf5);
        if (t - b->hitAt < .12) col = WHITE;
        DrawRectangleRec((Rectangle){X + i * big, Y + j * big, big, big}, Fade(col, alpha));
    }
    if (b->boss || b->hp < b->maxhp) { DrawRectangle(b->rx * TILE, Y - 9, 40, 5, Fade(BLACK, .6f)); DrawRectangle(b->rx * TILE + 1, Y - 8, 38 * b->hp / b->maxhp, 3, HEX(0xff5a6e)); }
}

// ---------- shots: magic, arrows, and the short waves of a blade ----------
void shoot(float x, float y, float dx, float dy, int power, bool crit, int pierce) {
    const Gear *g = gear_by_id(S.me.gear[S.me.cls][WEAPON]); const TypeDef *w = &TYPES[g ? g->type : T_WAND];
    for (int i = 0; i < MAX_BOLTS; i++) if (!G.bolts[i].alive) {
        G.bolts[i] = (Bolt){x, y, dx, dy, G.rx * TILE + 20, G.ry * TILE + 22, 0, {{0}}, 0, true, w->shot, power, my_stats().range, pierce, 0, w->fly, w->reach, crit, g ? g->color[0] : 0x4aa8ff, g ? g->color[1] : 0xe8f8ff}; return;
    }
}
void attack(double t) {
    Stats s = my_stats(); if (G.cur >= 0 || G.won || G.titleOn || G.paused || t - G.lastAtk < s.reload) return;
    G.lastAtk = t; sfx(SFX_SHOOT);
    bool magic = S.me.cls == WIZARD, crit = GetRandomValue(0, 99) < s.crit; const Gear *g = gear_by_id(S.me.gear[S.me.cls][WEAPON]);
    float sx = magic && G.orbx ? G.orbx : G.rx * TILE + 20, sy = magic && G.orby ? G.orby : G.ry * TILE + 22;
    shoot(sx, sy, G.aimx, G.aimy, crit ? s.power * 2 : s.power, crit, g ? TYPES[g->type].pierce : 0);
    for (int k = 0; magic && k < 10; k++) add_spark(sx, sy, (frand() - .5f) * 3.5f, (frand() - .5f) * 3.5f);
}

void update_bolts(double t, float dt) {
    for (int i = 0; i < MAX_BOLTS; i++) {
      float fly = G.bolts[i].fly; int steps = (int)ceilf(dt * 60 * fly / 12); float f60 = dt * 60 / (steps ? steps : 1);       // small steps, so a shot never jumps over a bug or a wall
      for (int part = 0; part < steps; part++) {
        Bolt *o = &G.bolts[i]; if (!o->alive) break;
        o->x += o->dx * fly * f60; o->y += o->dy * fly * f60; o->len += fly * f60;
        if (o->dx != 0 && o->dy == 0) o->y += (o->cy - o->y) * lerpk(.3f, dt / steps);
        if (o->dy != 0 && o->dx == 0) o->x += (o->cx - o->x) * lerpk(.3f, dt / steps);
        bool hit = false;
        for (int k = 0; k < G.nbugs; k++) {
            Bug *b = &G.bugs[k]; if (b->dead || (b->type == BUG_BLINK && !b->on) || o->hits >> k & 1) continue;
            if (hypotf(o->x - (b->rx * TILE + 20), o->y - (b->ry * TILE + 20)) < o->reach + (b->guardian ? 16 : b->boss ? 6 : 0)) {
                o->hits |= 1 << k; hit_bug(b, o->power, o->crit, t); if (o->pierce-- > 0) continue;
                hit = true; break;
            }
        }
        if (hit || o->len > o->range || shot_stops((int)floorf(o->x / TILE), (int)floorf(o->y / TILE))) { o->alive = false; break; }
        if (part < steps - 1) continue;
        if (o->ntr == 7) { memmove(o->tr[0], o->tr[1], sizeof(float) * 2 * 6); o->ntr = 6; }
        o->tr[o->ntr][0] = o->x; o->tr[o->ntr][1] = o->y; o->ntr++;
      }
    }
}

void draw_bolts(double t) {
    double ms = t * 1000; float a = ms / 80 * 57.2958f;               // spin in degrees
    for (int i = 0; i < MAX_BOLTS; i++) {
        Bolt *o = &G.bolts[i]; if (!o->alive) continue;
        float to = atan2f(o->dy, o->dx) * RAD2DEG, left = 1 - Clamp(o->len / o->range, 0, 1); Color main = HEX(o->c1), light = HEX(o->c2); Vector2 at = {o->x, o->y};
        if (o->kind == SHOT_SLASH) {                           // a crescent that grows and fades
            float r = 20 + 12 * (1 - left), a = fminf(1, left * 1.8f), wide = 62; Vector2 m = {o->x - o->dx * 14, o->y - o->dy * 14};
            glow(o->x, o->y, 30, main, .5f * a);
            DrawRing(m, r - 8, r, to - wide, to + wide, 16, Fade(main, .55f * a)); DrawRing(m, r - 4, r, to - wide * .8f, to + wide * .8f, 16, Fade(light, a)); continue;
        }
        if (o->kind == SHOT_STAB) {
            float a = fminf(1, left * 2.2f); glow(o->x, o->y, 18, main, .5f * a);
            for (int k = -1; k < 2; k += 2) DrawRectanglePro((Rectangle){o->x - o->dy * k * 4, o->y + o->dx * k * 4, 22, 3}, (Vector2){16, 1.5f}, to + k * 6, Fade(k < 0 ? light : main, a));
            continue;
        }
        if (o->kind == SHOT_ARROW) {
            bool strong = o->pierce > 1; glow(o->x, o->y, strong ? 34 : 16, main, strong ? .9f : .4f);
            for (int j = 0; j < o->ntr; j++) DrawRectanglePro((Rectangle){o->tr[j][0], o->tr[j][1], 14, strong ? 5 : 2}, (Vector2){14, strong ? 2.5f : 1}, to, Fade(strong ? light : main, j / 14.f));
            DrawRectanglePro((Rectangle){o->x, o->y, 26, 6}, (Vector2){20, 3}, to, HEX(0x0d0718)); DrawRectanglePro((Rectangle){o->x, o->y, 20, 3}, (Vector2){18, 1.5f}, to, HEX(0xc9a56b));
            DrawRectanglePro((Rectangle){o->x, o->y, 7, 7}, (Vector2){3.5f, 3.5f}, to + 45, light); DrawRectanglePro((Rectangle){o->x, o->y, 5, 7}, (Vector2){20, 3.5f}, to, main); continue;
        }
        if (o->kind == SHOT_STAR) {
            glow(o->x, o->y, 20, main, .5f);
            for (int k = 0; k < 2; k++) DrawPoly(at, 4, k ? 8 : 11, a * 1.6f, k ? main : HEX(0x0d0718));
            DrawRectanglePro((Rectangle){o->x, o->y, 20, 3}, (Vector2){10, 1.5f}, a * 1.6f, light); DrawRectanglePro((Rectangle){o->x, o->y, 3, 20}, (Vector2){1.5f, 10}, a * 1.6f, light); continue;
        }
        for (int j = 0; j < o->ntr; j++) {
            float r = 1 + j * .6f, x = o->tr[j][0], y = o->tr[j][1];
            Color c = Fade(j % 2 ? WHITE : main, j / 9.f);
            DrawRectangle((int)(x - r), (int)(y - 1), (int)(r * 2), 2, c);
            DrawRectangle((int)(x - 1), (int)(y - r), 2, (int)(r * 2), c);
        }
        glow(o->x, o->y, 34, o->c1 == 0x4aa8ff ? HEX(0x7fd4ff) : main, .9f);
        DrawRectanglePro((Rectangle){o->x, o->y, 20, 20}, (Vector2){10, 10}, a, HEX(0x1a1030));
        DrawRectanglePro((Rectangle){o->x, o->y, 16, 16}, (Vector2){8, 8}, a, main);
        DrawRectanglePro((Rectangle){o->x, o->y, 8, 8}, (Vector2){4, 4}, a, light);
        DrawRectanglePro((Rectangle){o->x, o->y, 24, 4}, (Vector2){12, 2}, -a * 1.4f, WHITE);
        DrawRectanglePro((Rectangle){o->x, o->y, 4, 24}, (Vector2){2, 12}, -a * 1.4f, WHITE);
    }
}
