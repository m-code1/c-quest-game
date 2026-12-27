// Draws a character of any class with its skin, armor, helmet, shield and weapon, and the pictures of all items
#include "game.h"
#include "rlgl.h"
#include <math.h>
#include <string.h>

static int rnd(double v) { return (int)floor(v + .5); }
static void R(int x, int y, int w, int h, unsigned c) { DrawRectangle(x, y, w, h, HEX(c)); }
static unsigned shade(unsigned c, float k) { return (unsigned)((c >> 16 & 255) * k) << 16 | (unsigned)((c >> 8 & 255) * k) << 8 | (unsigned)((c & 255) * k); }
Color rarity_color(int r) { static const unsigned c[] = {0xb9c0d0, 0x5fd080, 0x5aa8ff, 0xc07aff, 0xffc83a}; return HEX(c[r]); }

// ---------- colors ----------
static void colors_of(const Look *l, unsigned k[9]) {          // the skin, then armor and helmet over it
    memcpy(k, HERO_SKINS[l->cls][l->skin].c, 9 * sizeof *k);
    const Gear *a = gear_by_id(l->gear[ARMOR]), *h = gear_by_id(l->gear[HELMET]);
    if (a && a->look) { k[2] = a->color[0]; k[3] = a->color[1]; k[4] = a->color[2]; if (l->cls == WIZARD) k[8] = shade(a->color[2], .8f); }
    if (h && h->type != T_CROWN && l->cls != WARRIOR) { k[0] = h->color[0]; k[1] = h->color[2]; if (l->cls == WIZARD || l->cls == KNIGHT) k[7] = h->color[1]; }
}
static Color hero_color(char c, const unsigned *k, bool wizard) {
    if (c == 'o') return HEX(0x0d0718);
    if (wizard) switch (c) {
        case 'P': return HEX(k[0]); case 'p': return HEX(k[1]); case 'b': return HEX(k[2]); case 'v': return HEX(k[3]); case 'D': return HEX(k[4]);
        case 'y': return HEX(k[5]); case 'd': return HEX(k[6]); case 'L': return HEX(k[7]); case 'h': return HEX(k[8]);
        case 'w': return HEX(0xc8cfde); case 'e': return WHITE; default: return BLANK;
    }
    switch (c) {
        case 'H': return HEX(k[0]); case 'h': return HEX(k[1]); case 'A': return HEX(k[2]); case 'a': return HEX(k[3]); case 'B': return HEX(k[4]);
        case 'T': case 'E': return HEX(k[5]); case 'f': case 'd': return HEX(k[6]); case 'F': return HEX(shade(k[6], .82f)); case 'C': return HEX(k[7]);
        case 'G': return HEX(shade(k[3], .8f)); case 'L': return HEX(k[8]); case 'l': return HEX(shade(k[8], .6f));
        case 'w': return WHITE; case 'e': return HEX(0x1a1420); default: return BLANK;
    }
}
static void art(const char *const *rows, int n, float x, float y, float s, const unsigned c[3]) {       // 1 main, 2 light, 3 dark, o outline
    for (int j = 0; j < n; j++) for (int i = 0; rows[j] && rows[j][i]; i++) {
        char k = rows[j][i]; if (k == '.') continue;
        DrawRectangleRec((Rectangle){x + i * s, y + j * s, s, s}, k == 'o' ? HEX(0x0d0718) : HEX(c[k == '2' ? 1 : k == '3' ? 2 : 0]));
    }
}

// ---------- weapons: small squares along a line, like the wizard's staff ----------
static void stick(float x, float y, float a, float from, float to, float side, int w, unsigned c) {
    for (float d = from; d <= to + .1f; d += 3) R(rnd(x + cosf(a) * d - sinf(a) * side) - w / 2, rnd(y + sinf(a) * d + cosf(a) * side) - w / 2, w, w, c);
}
static void across(float x, float y, float a, float d, float from, float to, int w, unsigned c) { for (float s = from; s <= to + .1f; s += 3) stick(x, y, a, d, d, s, w, c); }
static void draw_weapon(const Gear *g, float x, float y, float a, float pull, double t) {              // a: where it points; pull: how far a bow is drawn, 0 to 1
    const unsigned edge = 0x0d0718, wood = 0x6e4520, m = g->color[0], l = g->color[1], d = g->color[2];
    switch (g->type) {
        case T_SWORD:
            stick(x, y, a, -4, 29, 0, 7, edge); across(x, y, a, 5, -7, 7, 6, edge); stick(x, y, a, -4, 3, 0, 4, wood); stick(x, y, a, 7, 28, 0, 4, m); stick(x, y, a, 7, 28, -1, 2, l); across(x, y, a, 5, -6, 6, 4, d);
            if (g->rarity >= EPIC) glow(x + cosf(a) * 18, y + sinf(a) * 18, 16, HEX(m), .35f + .15f * sinf(t * 5));
            break;
        case T_AXE:
            stick(x, y, a, -6, 27, 0, 6, edge); for (int s = 3; s <= 12; s += 3) stick(x, y, a, 21 - s * .6f, 21 + s * .6f, s, 6, edge);
            if (g->rarity > COMMON) for (int s = 3; s <= 12; s += 3) stick(x, y, a, 21 - s * .6f, 21 + s * .6f, -s, 6, edge);
            stick(x, y, a, -6, 27, 0, 3, wood); for (int s = 3; s <= 10; s += 3) stick(x, y, a, 21 - s * .6f, 21 + s * .6f, s, 4, s > 8 ? l : m);
            if (g->rarity > COMMON) for (int s = 3; s <= 10; s += 3) stick(x, y, a, 21 - s * .6f, 21 + s * .6f, -s, 4, s > 8 ? l : m);
            break;
        case T_HEAVY:
            stick(x, y, a, -6, 24, 0, 6, edge); for (int k = 0; k < 4; k++) across(x, y, a, 19 + k * 3, -10, 10, 6, edge);
            stick(x, y, a, -6, 18, 0, 3, wood); for (int k = 0; k < 3; k++) across(x, y, a, 20 + k * 3, -9, 9, 4, k == 0 ? d : k == 1 ? m : l);
            if (g->rarity >= EPIC) glow(x + cosf(a) * 23, y + sinf(a) * 23, 18, HEX(m), .35f + .15f * sinf(t * 5));
            break;
        case T_DAGGER:
            stick(x, y, a, -3, 15, 0, 6, edge); across(x, y, a, 3, -4, 4, 5, edge); stick(x, y, a, -3, 0, 0, 3, wood); stick(x, y, a, 5, 14, 0, 4, m); stick(x, y, a, 5, 14, -1, 2, l); across(x, y, a, 3, -3, 3, 3, d);
            break;
        case T_STARS: {
            float cx = x + cosf(a) * 7, cy = y + sinf(a) * 7, r = t * 4;
            for (int k = 0; k < 4; k++) stick(cx, cy, r + k * PI / 2, 0, 9, 0, 6, edge);
            for (int k = 0; k < 4; k++) { stick(cx, cy, r + k * PI / 2, 0, 5, 0, 4, m); stick(cx, cy, r + k * PI / 2, 8, 8, 0, 3, l); }
            break; }
        case T_BOW: {
            float bx = x - cosf(a) * 9, by = y - sinf(a) * 9; Vector2 e[2];
            for (int pass = 0; pass < 2; pass++) for (int k = -5; k <= 5; k++) { float b = a + k * .25f; int w = pass ? 3 : 6; R(rnd(bx + cosf(b) * 13) - w / 2, rnd(by + sinf(b) * 13) - w / 2, w, w, !pass ? edge : k % 2 ? l : m); }
            for (int k = 0; k < 2; k++) { float b = a + (k ? 1.3f : -1.3f); e[k] = (Vector2){bx + cosf(b) * 13, by + sinf(b) * 13}; }
            Vector2 hand = {bx + cosf(a) * (3 - pull * 6), by + sinf(a) * (3 - pull * 6)}; DrawLineEx(e[0], hand, 1.5f, HEX(0xe8ecf6)); DrawLineEx(hand, e[1], 1.5f, HEX(0xe8ecf6));
            if (pull > .3f) { stick(hand.x, hand.y, a, 0, 18, 0, 3, 0xc9a56b); stick(hand.x, hand.y, a, 20, 22, 0, 4, l); }
            if (g->rarity >= EPIC) glow(x, y, 18, HEX(m), .3f + .15f * sinf(t * 5));
            break; }
        case T_CROSSBOW:
            stick(x, y, a, -8, 17, 0, 7, edge); for (int s = -12; s <= 12; s += 3) stick(x, y, a, 14 - (s < 0 ? -s : s) * .4f, 14 - (s < 0 ? -s : s) * .4f, s, 7, edge);
            stick(x, y, a, -8, 16, 0, 4, m); for (int s = -12; s <= 12; s += 3) stick(x, y, a, 14 - (s < 0 ? -s : s) * .4f, 14 - (s < 0 ? -s : s) * .4f, s, 4, l);
            if (pull > .3f) stick(x, y, a, 2, 20, 0, 2, 0xe8ecf6);
            break;
        default: break;
    }
}

// ---------- the whole character ----------
static void draw_body(const char *const *body, const char *feet, float x, float y, float s, bool flip, const unsigned *k, bool wizard, bool blink, float alpha, int rows) {
    for (int j = 0; j < rows; j++) for (int i = 0; i < 13; i++) {
        char c = (j < 14 ? body[j] : feet)[flip ? 12 - i : i]; if (c == '.') continue;
        if (blink && !wizard) c = c == 'w' || c == 'e' ? 'f' : c == 'E' ? 'd' : c;
        DrawRectangleRec((Rectangle){x + i * s, y + j * s, s, s}, Fade(hero_color(c, k, wizard), alpha));
    }
}
static void draw_head_gear(const Look *l, float x, float y, float s, int view, bool flip) {            // view: 0 front, 1 back, 2 side
    const Gear *h = gear_by_id(l->gear[HELMET]); if (!h) return;
    char row[8][14]; const char *p[8];
    if (l->cls == WARRIOR && h->type == T_HELM) {
        for (int j = 0; j < 8; j++) { for (int i = 0; i < 13; i++) row[j][i] = HELM_ART[view][j][flip ? 12 - i : i]; row[j][13] = 0; p[j] = row[j]; }
        art(p, 8, x, y, s, h->color);
    }
    if (h->look > 0 && h->look < 6 && (view != 1 || h->look == 3 || h->look == 4)) art(ORNAMENT[h->look], 6, x, y - (h->look == 4 || h->look == 2 ? s : 0) - (h->look == 4 && l->cls == WIZARD ? s : 0), s, h->color);
}
static const char *const *body_of(int cls, int view) { return cls == WIZARD ? (view == 1 ? WIZ_BACK : view == 2 ? WIZ_SIDE : WIZ_FRONT) : view == 1 ? HERO_BACK[cls] : view == 2 ? HERO_SIDE[cls] : HERO_FRONT[cls]; }

void draw_hero(const Look *l, Pose p) {
    const ClassDef *c = &HEROES[l->cls]; const Gear *w = gear_by_id(l->gear[WEAPON]), *shield = gear_by_id(l->gear[SHIELD]);
    double ms = p.t * 1000; const int S = 3; bool f = p.face > 0, wizard = l->cls == WIZARD, back = p.aimy < 0, side = p.aimx != 0; int dir = f ? 1 : -1, view = back ? 1 : side ? 2 : 0;
    double bob = p.won ? -fabs(sin(ms / 140)) * 8 : p.moving ? -fabs(sin(ms / c->stepMs)) * c->bob : rnd(sin(ms / (l->cls == KNIGHT ? 700 : l->cls == ASSASSIN ? 320 : 450)));
    int x0 = rnd(p.x), y0 = rnd(p.y - 7 + bob); unsigned k[9]; colors_of(l, k);
    if (wizard) { glow(x0 + 19, y0 + 24, 40, HEX(0xb99bff), .4f + sinf(ms / 500) * .07f); glow(x0 + 19, y0 + 40, 26, WHITE, .12f); }       // soft halo
    else { glow(x0 + 19, y0 + 24, 38, HEX(k[5]), .2f + sinf(ms / 500) * .05f); glow(x0 + 19, y0 + 30, 30, WHITE, .14f); }

    // feet, shadows of a fast runner, and cloth that waves behind
    const char *const *ft = wizard ? (side ? WIZ_FEET_SIDE : WIZ_FEET_FRONT) : HERO_FEET[l->cls][side];
    const char *feet = p.moving ? ft[(int)(ms / (c->stepMs * 1.6)) % 2 ? 1 : 2] : ft[0]; bool blink = !back && fmod(ms, 3300) < 130;
    if (l->cls == ASSASSIN && p.moving) for (int n = 2; n; n--) draw_body(body_of(l->cls, view), feet, x0 - p.aimx * n * 9, y0 - p.aimy * n * 9, S, f, k, false, false, .3f / n, 15);
    if (!wizard && l->cls != KNIGHT) {                         // headband, hair or scarf
        int n = l->cls == ASSASSIN ? 5 : 3, row = l->cls == ASSASSIN ? 9 : l->cls == ARCHER ? 8 : 5; float hx = x0 + (view == 2 ? (f ? 3 : 10) : (f ? 2 : 11)) * S, lift = p.moving ? 1.6f : .5f;
        for (int i = 1; i <= n; i++) { float px = hx - dir * i * 3, py = y0 + row * S + sinf(ms / (p.moving ? 60 : 220) + i * .8f) * i * .7f - (lift - .8f) * i + i * .8f; R(rnd(px) - 2, rnd(py) - 2, 5, 5, 0x0d0718); R(rnd(px) - 1, rnd(py) - 1, 3, 3, l->cls == ARCHER ? k[7] : k[5]); }
    }
    draw_body(body_of(l->cls, view), feet, x0, y0, S, f, k, wizard, blink, 1, 15); draw_head_gear(l, x0, y0, S, view, f);
    if (wizard && blink) {                                     // blinking eyes
        DrawRectangle(x0 + (side && f ? 24 : 12), y0 + 24, 3, 6, HEX(k[6]));
        if (!side) DrawRectangle(x0 + 24, y0 + 24, 3, 6, HEX(k[6]));
    }

    // the hand and what it holds
    double cast = fmax(0, 1 - p.sinceAtk / .26), hx = x0 + (f ? 10 : 2) * S + 1.5, hy = y0 + 13 * S + 1.5; float aim = p.aimx ? (p.aimx > 0 ? 0 : PI) : p.aimy ? (p.aimy > 0 ? PI / 2 : -PI / 2) : f ? 0 : PI, rest = f ? 0 : PI;
    if (wizard) { hx += dir * cast * 3; hy -= cast * 10; draw_staff(&p, hx, hy, w); R(rnd(hx) - 2, rnd(hy) - 2, 4, 4, 0x5a2fa6); R(rnd(hx) - 2, rnd(hy) + 1, 4, 1, 0xf5a623); return; }
    hy -= 4; if (!p.picture) G.orbx = G.orby = 0;
    float swing = p.sinceAtk < .24 ? ease_out(p.sinceAtk / .24) : 0; ShotKind kind = w ? TYPES[w->type].shot : SHOT_SLASH;
    if (kind == SHOT_ARROW) { float a = p.aimy ? aim : rest; hx += cosf(a) * 9; hy += sinf(a) * 9 - 3; if (w) draw_weapon(w, hx, hy, a, fminf(1, p.sinceAtk / .4), p.t); }
    else if (kind == SHOT_STAB || kind == SHOT_STAR) {
        float out = swing > 0 ? sinf(swing * PI) * 11 : 0, a = swing > 0 ? aim : rest - dir * .5f;
        if (w && w->look) { float ox = x0 + (f ? 2 : 10) * S + 1.5; draw_weapon(w, ox + cosf(aim) * out * .5f, hy + sinf(aim) * out * .5f, swing > 0 ? aim : rest - dir * .9f, 0, p.t); }
        hx += cosf(aim) * out; hy += sinf(aim) * out; if (w) draw_weapon(w, hx, hy, a, 0, p.t);
    } else if (w) draw_weapon(w, hx, hy, swing > 0 ? aim + dir * (-1.8f + 2.9f * swing) : rest - dir * (1.05f + .05f * sinf(ms / 450)), 0, p.t);
    R(rnd(hx) - 3, rnd(hy) - 3, 6, 6, 0x0d0718); R(rnd(hx) - 2, rnd(hy) - 2, 4, 4, l->cls == WARRIOR || l->cls == ARCHER ? k[6] : k[3]);          // fist
    if (shield) art(SHIELD_ART, 8, x0 + (f ? -1 : 8) * S, y0 + 7 * S, S, shield->color);
}
void draw_hero_big(const Look *l, Pose p, float cx, float feet, float scale) {
    p.x = 0; p.y = 7; p.picture = true;
    rlPushMatrix(); rlTranslatef(cx - 19.5f * scale, feet - 45 * scale, 0); rlScalef(scale, scale, 1); draw_hero(l, p); rlPopMatrix();
}
void draw_portrait(const Look *l, float x, float y, float size, double t) {
    unsigned k[9]; colors_of(l, k); float s = size / 14;
    draw_body(body_of(l->cls, 0), "", x + s * .5f, y + s * .8f, s, true, k, l->cls == WIZARD, fmod(t, 3.3) < .13, 1, 13); draw_head_gear(l, x + s * .5f, y + s * .8f, s, 0, true);
}

// ---------- pictures of items ----------
void draw_gear_icon(const Gear *g, float x, float y, float size, double t) {
    enum { VEST = 10 }; float s = size / 10;
    switch (TYPES[g->type].slot) {
        case WEAPON:
            rlPushMatrix(); rlTranslatef(x, y, 0); rlScalef(size / 40, size / 40, 1);
            if (g->type == T_WAND) { Pose p = {.t = t, .face = 1, .picture = true, .sinceAtk = 9}; draw_staff(&p, 11, 32, g); }
            else if (g->type == T_BOW) draw_weapon(g, 24, 16, -PI / 4, 0, t); else if (g->type == T_CROSSBOW) draw_weapon(g, 15, 25, -PI / 4, 0, t);
            else if (g->type == T_STARS) draw_weapon(g, 15, 25, -PI / 4, 0, 0);
            else if (g->type == T_DAGGER) { rlTranslatef(g->look ? 0 : -8, g->look ? 0 : 6, 0); rlScalef(1.35f, 1.35f, 1); if (g->look) { draw_weapon(g, 12, 23, -PI * .7f, 0, t); draw_weapon(g, 18, 23, -PI * .3f, 0, t); } else draw_weapon(g, 14, 22, -PI / 4, 0, t); }
            else draw_weapon(g, 10, 30, -PI / 4, 0, t);
            rlPopMatrix(); break;
        case ARMOR: art(ICON_ART[VEST], 10, x, y, s, g->color); break;
        case HELMET: {
            Look l = {g->type == T_HAT ? WIZARD : g->type == T_HELM ? WARRIOR : g->look == 2 ? ARCHER : ASSASSIN}; l.gear[HELMET] = g->id; float q = size / 13;
            if (g->type == T_CROWN) { art(ORNAMENT[4], 4, x - size * .15f, y + size * .22f, size / 10, g->color); break; }
            unsigned k[9]; colors_of(&l, k); int rows = g->type == T_HAT ? 7 : g->type == T_HELM ? 0 : g->look == 2 ? 5 : 8;
            draw_body(body_of(l.cls, g->look == 5 && g->type == T_HOOD ? 1 : 0), "", x, y + size * .2f, q, false, k, l.cls == WIZARD, false, 1, rows); draw_head_gear(&l, x, y + size * .2f, q, 0, false); break; }
        case SHIELD: art(SHIELD_ART, 8, x + size * .125f, y, size / 8, g->color); break;
        default: art(ICON_ART[g->look], 10, x, y, s, g->color); break;
    }
}
void draw_skill_icon(int cls, float x, float y, float size, Color c) {
    float r = size / 2; Vector2 m = {x, y};
    switch (cls) {
        case WIZARD: for (int i = 0; i < 8; i++) { float a = i * PI / 4; DrawLineEx((Vector2){x + cosf(a) * r * .3f, y + sinf(a) * r * .3f}, (Vector2){x + cosf(a) * r, y + sinf(a) * r}, size * .09f, c); } DrawCircleV(m, r * .22f, c); break;
        case WARRIOR: for (int i = 0; i < 3; i++) DrawRing(m, r * .72f, r, i * 120, i * 120 + 85, 14, c); DrawCircleV(m, r * .25f, c); break;
        case ARCHER: DrawLineEx((Vector2){x - r, y + r}, (Vector2){x + r * .6f, y - r * .6f}, size * .1f, c); DrawTriangle((Vector2){x + r, y - r}, (Vector2){x + r * .1f, y - r * .75f}, (Vector2){x + r * .75f, y - r * .1f}, c); break;
        case ASSASSIN: for (int i = 0; i < 3; i++) { float q = x - r + i * r * .65f; DrawLineEx((Vector2){q, y - r * .8f}, (Vector2){q + r * .7f, y}, size * .1f, c); DrawLineEx((Vector2){q + r * .7f, y}, (Vector2){q, y + r * .8f}, size * .1f, c); } break;
        default: DrawRectangleRec((Rectangle){x - r * .8f, y - r, r * 1.6f, r}, c); DrawTriangle((Vector2){x - r * .8f, y}, (Vector2){x, y + r}, (Vector2){x + r * .8f, y}, c); break;
    }
}
void draw_coin(float x, float y, float r) {
    DrawCircleV((Vector2){x, y}, r, HEX(0x9a6a10)); DrawCircleV((Vector2){x, y}, r * .8f, HEX(0xf5c542)); DrawRectangleRec((Rectangle){x - r * .15f, y - r * .4f, r * .3f, r * .8f}, HEX(0x9a6a10));
}
