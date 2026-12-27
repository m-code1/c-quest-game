// The wizard's staff with its floating orb (port of wizard.js), and your hero as it stands in the world
#include "game.h"
#include <math.h>

static int rnd(double v) { return (int)floor(v + .5); }      // like JavaScript Math.round
static void R(int x, int y, int w, int h, unsigned c) { DrawRectangle(x, y, w, h, HEX(c)); }

void draw_staff(const Pose *p, double hx, double hy, const Gear *g) {
    double ms = p->t * 1000; int dir = p->face > 0 ? 1 : -1; bool moon = !g || g->id == 20;       // the moon staff keeps its own blues
    unsigned main = moon ? 0x6fb3ff : g->color[0], light = moon ? 0xbfe6ff : g->color[1], head = moon ? 0x3d7fe0 : g->color[2], spike = moon ? 0x5aa0f0 : g->color[0];
    const unsigned edge = moon ? 0x0d2a5a : 0x14102a; Color shine = moon ? HEX(0x7fd4ff) : HEX(main);
    int ox = rnd(hx + dir * 16), oy = rnd(hy - 16 + sin(ms / 240) * .5);
    if (!p->picture) { G.orbx = ox; G.orby = oy; }

    for (int k = 0; k <= 3; k++) R(rnd(hx + dir * k * 3) - 3, rnd(hy - k * 3) - 3, 6, 6, edge);                                   // shaft: ends in the socket, so nothing shows behind the orb
    for (int k = 0; k <= 3; k++) R(rnd(hx + dir * k * 3) - 2, rnd(hy - k * 3) - 2, 4, 4, k == 3 ? 0xc9a15a : (k % 2 ? main : 0xe8f8ff));
    bool firing = p->sinceAtk < .22;
    glow(ox, oy, firing ? 30 : 16, shine, firing ? 1 : .5f + .25f * sinf(ms / 200));

    // crescent head
    static const int arc[6][2] = {{7,7},{9,3},{9,-1},{8,-5},{5,-8},{1,-9}};
    static const int spk[4][2] = {{12,-3},{11,-8},{6,-12},{1,-12}};
    for (int i = 0; i < 4; i++) R(ox - dir * spk[i][0] - 3, oy + spk[i][1] - 3, 6, 6, edge);
    for (int i = 0; i < 6; i++) R(ox - dir * arc[i][0] - 3, oy + arc[i][1] - 3, 6, 6, edge);
    for (int i = 0; i < 6; i++) { R(ox - dir * arc[i][0] - 2, oy + arc[i][1] - 2, 4, 4, head); R(ox - dir * arc[i][0] - 2, oy + arc[i][1] - 2, 2, 2, light); }
    for (int i = 0; i < 4; i++) { R(ox - dir * spk[i][0] - 2, oy + spk[i][1] - 2, 4, 4, spike); R(ox - dir * spk[i][0] - 1, oy + spk[i][1] - 2, 1, 2, moon ? 0xd8f2ff : light); }
    int kx = ox - dir * 5;
    R(kx - 4, oy + 3, 8, 8, edge); R(kx - 3, oy + 4, 6, 6, head); R(kx - 3, oy + 4, 6, 2, light);

    // floating orb
    int bx = ox, by = oy - 1 + rnd(sin(ms / 260) * 2); unsigned rim = moon ? 0x1a4a8a : head;
    R(bx - 4, by - 2, 8, 4, rim); R(bx - 2, by - 4, 4, 8, rim); R(bx - 3, by - 3, 6, 6, rim);
    R(bx - 3, by - 1, 6, 2, main); R(bx - 1, by - 3, 2, 6, main); R(bx - 2, by - 2, 4, 4, main);
    R(bx - 2, by - 2, 4, 4, light); R(bx - 1, by - 1, 2, 2, 0xffffff);
    for (int i = 0; i < 4; i++) {
        double an = ms / 500 + i * 1.571;
        DrawRectangle(rnd(bx + cos(an) * 8), rnd(by + sin(an) * 8), 2, 2, Fade(WHITE, .5f + .4f * sinf(ms / 200 + i)));
    }
    if (p->picture) return;
    int alive = 0; for (int i = 0; i < MAX_SPARKS; i++) alive += G.sparks[i].alive;
    if (!G.paused && GetRandomValue(0, 99) < 10 && alive < 14)
        add_spark(ox, oy, (GetRandomValue(0, 1000) / 1000.f - .5f) * .8f, -.3f - GetRandomValue(0, 500) / 1000.f);
}

void draw_player(double t, float X, float Y, bool moving) {
    Look l = my_look(); double ms = t * 1000; float cx = X + 20, cy = G.ry * TILE + 18;
    float spin = G.skillAt >= 0 ? progress(t - G.skillT0, .4f) : 1; Pose p = {t, X, Y, G.face, G.aimx, G.aimy, moving, G.won, false, t - G.lastAtk};
    if (spin < 1 && l.cls == WARRIOR) {                        // whirlwind: turns around while a ring of steel flies out
        int turn = (int)(spin * 8) % 4; static const int a[4][2] = {{1,0},{0,1},{-1,0},{0,-1}}; p.aimx = a[turn][0]; p.aimy = a[turn][1]; p.face = turn < 2 ? 1 : -1; p.sinceAtk = .1;
        for (int i = 0; i < 3; i++) DrawRing((Vector2){cx, cy}, 34 + 30 * spin - i * 5, 38 + 30 * spin - i * 5, spin * 720 + i * 120, spin * 720 + i * 120 + 95, 20, Fade(i ? HEX(0xd5dbe8) : WHITE, (1 - spin) * .9f));
    }
    draw_hero(&l, p);
    if (G.stone) for (int i = 0; i < 6; i++) { float a = ms / 700 + i * 1.047f; DrawRectangle(cx + cosf(a) * 24 - 3, cy + sinf(a) * 20 - 3, 6, 6, HEX(i % 2 ? 0x9aa4b8 : 0x6b7288)); }
    if (G.clock < G.wall) {                                    // shield wall: a bubble that blinks before it ends
        float left = G.wall - G.clock, a = left < 1 && (int)(ms / 100) % 2 ? .25f : .7f;
        glow(cx, cy, 44, HEX(0x7fb4ff), .35f); DrawPolyLinesEx((Vector2){cx, cy}, 8, 31 + sinf(ms / 120), 22.5f, 3, Fade(HEX(0xbfe0ff), a));
    }
}
