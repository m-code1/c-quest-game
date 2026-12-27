// World: background texture, tiles and objects, dust, dark rooms
#include "game.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

RenderTexture2D bgTex;

void glow(float x, float y, float r, Color c, float a) {
#if RAYLIB_VERSION_MAJOR >= 6                  // raylib 6 takes the center as a Vector2
    DrawCircleGradient((Vector2){x, y}, r, Fade(c, a), Fade(c, 0));
#else
    DrawCircleGradient((int)x, (int)y, r, Fade(c, a), Fade(c, 0));
#endif
}
void shadow(float x, float y) { DrawEllipse((int)x + 20, (int)y + 37, 13, 4, Fade(BLACK, .3f)); }

int room_col(const LevelDef *lv, float x) {     // an arena (cross 2) is one big room
    if (lv->cross == 2) return 0;
    return lv->cross ? (x < 7 ? 0 : x < 12 ? 1 : 2) : (x < 5 ? 0 : x < 10 ? 1 : x < 15 ? 2 : 3);
}
int room_of(float x, float y) {                // the rows below (and, in the cross, above) the main rooms are separate caves
    if (G.lv->cross == 2) return 0;
    int band = G.lv->cross ? (y < 3 ? 1 : y < 8 ? 0 : 2) : y > 6 ? 1 : 0;
    return room_col(G.lv, x) + 4 * band;
}
bool main_room(int room) { return room < 4; }
char tile_at(int x, int y) {
    if (x < 0 || y < 0 || y >= G.H || x >= MAP_W) return 0;
    return G.map[y][x];
}
static int hs(int x, int y, int k) {   // same pseudo-random numbers as the web version
    unsigned v = (unsigned)(((long long)x * 73856093) ^ ((long long)y * 19349663) ^ ((long long)k * 83492791));
    return v % 100;
}

void draw_wall(int x, int y) {
    int X = x * TILE, Y = y * TILE;
    DrawRectangle(X, Y, TILE, TILE, HEX(G.lv->wall[room_col(G.lv, x)]));
    DrawRectangle(X + 2, Y + 2, TILE - 4, TILE / 2 - 3, Fade(WHITE, .08f));
    DrawRectangle(X + 2, Y + TILE / 2 + 1, TILE - 4, TILE / 2 - 3, Fade(WHITE, .08f));
    DrawRectangle(X, Y + TILE - 3, TILE, 3, Fade(BLACK, .25f));
    DrawRectangle(X + (y % 2 ? 10 : 28), Y, 2, TILE, Fade(BLACK, .25f));
}
// Draw floor, walls and floor details once per level into bgTex
void build_background(void) {
    if (bgTex.id) UnloadRenderTexture(bgTex);
    bgTex = LoadRenderTexture(VIEW_W, G.H * TILE);
    const LevelDef *lv = G.lv;
    BeginTextureMode(bgTex);
    ClearBackground(BLACK);
    for (int y = 0; y < G.H; y++) for (int x = 0; x < MAP_W; x++) {
        int r = room_col(lv, x), X = x * TILE, Y = y * TILE;
        if (G.map[y][x] == '#') draw_wall(x, y);
        else {
            DrawRectangle(X, Y, TILE, TILE, HEX(lv->floor[r][(x + y) % 2]));
            for (int k = 0; k < 3; k++) if (hs(x, y, k) < 45) {
                int dx = hs(x, y, k + 5) % 30 + 4, dy = hs(x, y, k + 9) % 30 + 4;
                Color c = Fade(HEX(lv->detail[r]), .55f);
                if (r == 0) { DrawRectangle(X + dx, Y + dy, 2, 6, c); DrawRectangle(X + dx + 3, Y + dy + 2, 2, 4, c); }
                else if (r == 1) DrawRectangle(X + dx, Y + dy, 7, 4, c);
                else if (r == 2) { DrawRectangle(X + dx, Y + dy, 8, 2, c); DrawRectangle(X + dx + 6, Y + dy + 2, 2, 6, c); }
                else DrawRectangle(X + dx, Y + dy, 5, 5, c);
            }
        }
    }
    EndTextureMode();
}

static void draw_torches(double t) {
    int xs[4] = {2, 7, 12, 17};
    for (int i = 0; i < 4; i++) {
        float X = xs[i] * TILE + 20, f = sinf(t * 1000 / 90 + xs[i]) * 2;
        glow(X, 52, 60, HEX(0xffb347), .35f + sinf(t * 1000 / 120 + xs[i]) * .08f);
        DrawRectangle(X - 2, 22, 4, 12, HEX(0x5a3b1a));
        DrawEllipse(X, 18, 5, 9 + f, HEX(0xff8a1f));
        DrawEllipse(X, 20, 3, 5 + f / 2, HEX(0xffe27a));
    }
}

static void draw_objects(double t) {
    double ms = t * 1000;
    for (int y = 0; y < G.H; y++) for (int x = 0; x < MAP_W; x++) {
        char ch = G.map[y][x]; int X = x * TILE, Y = y * TILE;
        if (ch >= '1' && ch <= '4') {                                   // quest terminal
            bool d = G.solved[ch - '1'];
            DrawRectangle(X + 5, Y + 26, 30, 10, HEX(0x222a38));
            DrawRectangle(X + 7, Y + 6, 26, 24, HEX(0x2f3a4d));
            int step = S.steps[G.level][ch - '1']; bool off = !step && !terminal_on(ch - '1');          // off: waiting for power
            if (!d && !off) glow(X + 20, Y + 18, 34, HEX(0x4cff9a), .3f + sinf(ms / 260 + x) * .15f);
            DrawRectangle(X + 10, Y + 9, 20, 17, HEX(0x06120c));
            for (int k = 0; k < 3; k++) DrawRectangle(X + 11 + k * 7, Y + 30, 4, 3, HEX(k < step ? 0xffd54a : 0x4a5568));       // one light per challenge
            if (off) { if (((int)(ms / 500)) % 2) DrawRectangle(X + 17, Y + 15, 6, 5, HEX(0xff4d4d)); continue; }
            Color tc = d ? HEX(0x9fe8c0) : HEX(0x4cff9a);
            ui_text(d ? "OK" : TextFormat("C>%c", ch), X + 12, Y + 13, 10, tc);
            if (!d && ((int)(ms / 400)) % 2) DrawRectangle(X + 23, Y + 23, 6, 2, tc);   // cursor under the number
        }
        if (ch >= 'a' && ch <= 'd' && !G.solved[ch - 'a']) {            // locked gate
            glow(X + 20, Y + 20, 34, HEX(0xff4d4d), .3f);
            for (int k = 0; k < 4; k++)
                DrawRectangle(X + 4 + k * 9, Y + 2, 5, 36, (((int)(ms / 150)) + k) % 4 ? HEX(0xd9534f) : HEX(0xff9a9a));
            DrawRectangle(X + 15, Y + 20, 10, 8, WHITE);                // little padlock
            DrawRectangleLinesEx((Rectangle){X + 16, Y + 14, 8, 8}, 1, WHITE);
        }
        if (ch == '*') {                                                // treasure chest
            bool o = G.solved[3];
            shadow(X, Y);
            if (o) glow(X + 20, Y + 18, 40, HEX(0xffd54a), .5f + sinf(ms / 200) * .15f);
            DrawRectangle(X + 5, Y + 14, 30, 20, o ? HEX(0xf5c542) : HEX(0x8a5a2b));
            DrawRectangle(X + 5, Y + (o ? 8 : 14), 30, o ? 8 : 7, o ? HEX(0xffe58a) : HEX(0x6e4520));
            DrawRectangle(X + 5, Y + 22, 30, 3, HEX(0x3b2f10));
            DrawRectangle(X + 18, Y + 20, 5, 7, o ? WHITE : LIGHTGRAY);
        }
    }
}

static void draw_dust(double t) {
    double ms = t * 1000;
    for (int i = 0; i < DUST_COUNT; i++) {
        Dust *p = &G.dust[i];
        int r = room_col(G.lv, p->x / TILE);
        if (!G.paused) { p->y -= p->v * (r == 2 ? 1.4f : .5f); p->x += sinf(ms / 700 + p->p) * .3f; }
        if (p->y < 0) { p->y = G.H * TILE; p->x = GetRandomValue(0, VIEW_W); }
        r = room_col(G.lv, p->x / TILE);
        DrawRectangle((int)p->x, (int)p->y, 2, 2, Fade(HEX(G.lv->particle[r]), .4f + .4f * sinf(ms / 300 + p->p)));
    }
}

static void draw_fog(double t) {
    double ms = t * 1000;
    for (int i = 0; i < G.lv->nfog; i++) {
        const FogDef *f = &G.lv->fog[i];
        if (!G.paused) G.fogA[i] += ((G.solved[f->q] ? 0 : 1) - G.fogA[i]) * .05f;
        float a = G.fogA[i]; if (a < .01f) continue;
        int x = f->c * TILE, y = f->r * TILE, w = f->w * TILE, h = f->h * TILE, cx = x + w / 2, cy = y + (h > 7 * TILE ? 7 * TILE : h) / 2;
        DrawRectangle(x, y, w, h, Fade(HEX(0x05060d), .94f * a));
        if (sinf(ms / 800 + i * 2) > .5f) { DrawRectangle(cx - 14, cy + 30, 5, 5, Fade(HEX(0xff4d4d), a)); DrawRectangle(cx + 4, cy + 30, 5, 5, Fade(HEX(0xff4d4d), a)); }
        const char *a1 = "Dark room", *a2 = TextFormat("Solve key %d to light it", f->q + 1);
        Color c = Fade(HEX(0x7b84a8), a * a * (.78f + .22f * sinf(ms / 900 + i * 1.3f)));      // slow glow while locked
        float dy = -18 * (1 - a);                                                             // floats away when the room lights up
        center_slide(a1, cx, cy - 12, 16, c, dy);
        center_slide(a2, cx, cy + 8, 12, c, dy);
    }
}

// Everything that lives in the world (drawn inside the camera)
void draw_world(double t) {
    DrawTextureRec(bgTex.texture, (Rectangle){0, 0, VIEW_W, -(float)(G.H * TILE)}, (Vector2){0, 0}, WHITE);
    draw_torches(t);
    draw_ground_objects(t);
    draw_objects(t); if (G.arena) draw_dangers(t);
    for (int i = 0; i < G.nbugs; i++) draw_bug(&G.bugs[i], t);
    float X = G.rx * TILE;
    bool mv = hypotf(G.px - G.rx, G.py - G.ry) > .05f;
    float Y = G.ry * TILE - (mv ? fabsf(sinf(t * 1000 / 70)) * 3 : 0);
    if (G.clock > G.inv || ((int)(t * 1000 / 90)) % 2) {
        shadow(X, G.ry * TILE);
        draw_player(t, X, Y, mv);
    }
    float cx = X + (G.face > 0 ? -14 : 34), cy = Y - 6 + sinf(t * 1000 / 200) * 3;      // companion chip
    Color chip = reward_color();
    glow(cx + 4, cy + 4, 16, chip, .5f);
    DrawRectangle(cx, cy, 8, 8, chip); DrawRectangle(cx + 2, cy + 2, 4, 4, HEX(0x0b3a44));
    draw_dust(t);
    draw_bolts(t); if (G.arena) draw_shots(t);
    draw_sparks();
    draw_fog(t);
    draw_labels(t);
    draw_notes(t);
}
