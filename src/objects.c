// Puzzle objects: keys and doors, crates and plates, the lever, bridges, beams, spikes, cracks, chests, signs and flags.
// Map letters:  k brass key   L key door    B crate   o plate   O stone door (open while every plate is held)
//   v lever (w pulled)   ~ pool (a crate fills it: ,)   = bridge   | beam   A vault door (the last three need a challenge)
//   ^ spikes    % cracked wall    E guard door    C chest (Z open)    g gem    h heart    S sign    F checkpoint flag
#include "game.h"
#include <math.h>
#include <string.h>

static const double SPIKES_UP = 1.0, SPIKES_ROUND = 2.6;      // edit me: seconds the spikes are out, seconds per round
static int numbered(char kind, int x, int y) {                 // which one is this, counting the original map row by row?
    int n = 0; for (int j = 0; j < G.H; j++) for (int i = 0; i < MAP_W; i++) { if (i == x && j == y) return n; n += G.lv->map[j][i] == kind; }
    return n;
}
static int gem_number(int x, int y) {                          // gems on the floor first, then those in chests
    if (G.lv->map[y][x] == 'g') return numbered('g', x, y);
    int n = numbered('g', MAP_W, MAP_MAX_H), c = numbered('C', x, y); for (int i = 0; i < c; i++) n += G.lv->chests[i] == 'g';
    return n;
}
static Crate *crate_at(int x, int y) { for (int i = 0; i < G.ncrates; i++) if (G.crates[i].x == x && G.crates[i].y == y) return &G.crates[i]; return NULL; }
void objects_load(void) {
    for (int y = 0; y < G.H; y++) for (int x = 0; x < MAP_W; x++) {
        if (G.map[y][x] == 'B') { G.map[y][x] = '.'; if (G.ncrates < MAX_CRATES) G.crates[G.ncrates++] = (Crate){x, y, x, y, x, y}; }
        if (G.map[y][x] == 'g' && S.gems[G.level] >> gem_number(x, y) & 1) G.map[y][x] = '.';       // already found
    }
}

// ---------- state of the machines ----------
static bool plates_held(void) {
    int n = 0; for (int y = 0; y < G.H; y++) for (int x = 0; x < MAP_W; x++) if (G.map[y][x] == 'o') { n++; if (!crate_at(x, y) && !(G.px == x && G.py == y)) return false; }
    return n > 0;
}
static int guards_left(void) { int n = 0; for (int i = 0; i < G.nbugs; i++) n += G.bugs[i].guard && !G.bugs[i].dead; return n; }
bool terminal_on(int i) { char c = G.lv->needs[i]; return c == 'v' ? G.lever : c == 'o' ? plates_held() : c == 'e' ? !guards_left() : true; }
static int source(char device) { const char *s = strchr(G.lv->powers, device); return s ? (int)(s - G.lv->powers) : -1; }
bool powered(char device) { int i = source(device); return i >= 0 && S.steps[G.level][i] > 1; }
static bool spikes_out(int x, int y) { return fmod(G.clock + (x + y) % 2 * SPIKES_ROUND / 2, SPIKES_ROUND) < SPIKES_UP; }
bool floor_tile(int x, int y) { char c = tile_at(x, y); return c && strchr(".P,oF", c) && !crate_at(x, y); }

static void puff(int x, int y) { for (int i = 0; i < 10; i++) add_spark(x * TILE + 20, y * TILE + 20, GetRandomValue(-15, 15) / 10.f, GetRandomValue(-15, 15) / 10.f); }
static bool blocked(const char *why) { sfx(SFX_WRONG); say(why); return false; }
static void crack_open(int x, int y) { G.map[y][x] = '.'; puff(x, y); G.shake = 6; sfx(SFX_GATE); say("The wall crumbles. You found a hidden passage!"); on_event(EV_SECRET); }
static void pull(int x, int y) {
    if (G.map[y][x] != 'v') { say("The lever is already pulled."); return; }
    G.map[y][x] = 'w'; G.lever = true; G.doing = 'v'; G.doingT0 = game_time(); puff(x, y); sfx(SFX_GATE);
    const char *s = strchr(G.lv->needs, 'v'); say(s ? TextFormat("Clunk! Terminal %d has power now.", (int)(s - G.lv->needs) + 1) : "Clunk!");
}
static void take(char what, int x, int y) {
    puff(x, y); sfx(SFX_PICK);
    if (what == 'k') { G.brass++; say("You found a brass key. It opens a door with a keyhole."); }
    else if (what == 'g') { S.gems[G.level] |= 1 << gem_number(x, y); int n = bits(S.gems[G.level]); say(n == GEMS ? "That was the last gem of this world!" : TextFormat("A gem! You have %d of %d in this world.", n, GEMS)); on_event(EV_GEM); }
    else { if (G.hearts < max_hearts()) G.hearts++; say("A heart! You feel better."); }
}
static bool go_home(Crate *c) {                                // back to where it started, or to a free starting place if another crate stands there
    for (int i = -1; i < G.ncrates; i++) {
        int x = i < 0 ? c->hx : G.crates[i].hx, y = i < 0 ? c->hy : G.crates[i].hy; Crate *there = crate_at(x, y);
        if ((there && there != c) || (G.px == x && G.py == y)) continue;
        if (there == c) return false;                          // it is there already
        c->x = x; c->y = y; c->rx = x; c->ry = y; puff(x, y); return true;
    }
    return false;
}
static bool push(Crate *c, int dx, int dy) {
    int x = c->x + dx, y = c->y + dy; char t = tile_at(x, y);
    if ((t != '~' && !floor_tile(x, y)) || t == 'F' || room_of(x, y) != room_of(c->hx, c->hy)) return blocked("The crate will not move that way. Attack it to put it back where it was.");
    for (int i = 0; i < G.nbugs; i++) if (!G.bugs[i].dead && G.bugs[i].x == x && G.bugs[i].y == y) return blocked("A bug is in the way of the crate.");
    c->x = x; c->y = y; sfx(SFX_PUSH);
    if (t == '~') { G.map[y][x] = ','; puff(x, y); go_home(c); say("Splash! The crate fills the gap, and a new one appears where it stood."); }
    else if (t == 'o') say(plates_held() ? "Click! Every plate is held down now." : "Click! One more plate is still up.");
    return true;
}
bool use_object(int x, int y, int dx, int dy) {
    Crate *c = crate_at(x, y); if (c) return push(c, dx, dy);
    char t = tile_at(x, y); int from = source(t) + 1;
    switch (t) {
        case '%': crack_open(x, y); return false;
        case 'L': if (!G.brass) return blocked("Locked. This door needs a brass key."); G.brass--; G.map[y][x] = '.'; puff(x, y); sfx(SFX_GATE); say("The brass key fits. The door is open!"); return false;
        case 'O': if (!plates_held()) return blocked("A stone door. It opens while every pressure plate is held down."); G.map[y][x] = '.'; say("The stone door locks open behind you."); return true;
        case 'E': if (guards_left()) return blocked(TextFormat("Sealed by the guards. %d of them left to defeat.", guards_left())); G.map[y][x] = '.'; return true;
        case 'A': return powered('A') || blocked(TextFormat("A vault. Solve a second challenge at terminal %d to open it.", from));
        case '=': return powered('=') || blocked(TextFormat("The bridge has no power. Repair a program at terminal %d to switch it on.", from));
        case '|': if (!powered('|')) { sfx(SFX_ZAP); hurt(TextFormat("Zap! -1 heart. A second challenge at terminal %d switches these beams off.", from)); return false; } return true;
        case '~': return blocked(TextFormat("You cannot cross the %s.", G.lv->poolName));
        case 'T': boss_terminal(numbered('T', x, y)); return false;
        case 'S': sfx(SFX_CLICK); say(G.lv->signs[numbered('S', x, y)]); return false;
        case 'v': case 'w': pull(x, y); return false;
        case 'Z': say("The chest is empty."); return false;
        case 'C': { int n = numbered('C', x, y); char in = G.lv->chests[n]; G.map[y][x] = 'Z'; take(in == 'g' && S.gems[G.level] >> gem_number(x, y) & 1 ? 'h' : in, x, y); hero_chest(n); return false; }   // a gem you have already is a heart now
    }
    return true;
}
void step_on(int x, int y) {
    char t = tile_at(x, y);
    if (t == 'k' || t == 'g' || t == 'h') { G.map[y][x] = '.'; take(t, x, y); }
    if (t == 'F' && (G.cpx != x || G.cpy != y)) { G.cpx = x; G.cpy = y; puff(x, y); sfx(SFX_CLICK); say("Checkpoint! You come back here if a bug bites you."); }
}
bool shot_stops(int x, int y) {
    Crate *c = crate_at(x, y); char t = tile_at(x, y);
    if (c) { if (go_home(c)) { puff(x, y); sfx(SFX_PUSH); say("The crate is back where it started."); } return true; }
    if (!t || t == '#' || t == 'T' || (t >= '1' && t <= '4') || (t >= 'a' && t <= 'd' && !G.solved[t - 'a'])) return true;
    if (t == '%') { crack_open(x, y); return true; }
    if (t == 'v') { pull(x, y); return true; }
    if (t == 'E' || t == 'L' || t == 'C' || t == 'Z' || t == 'S' || t == 'w') return true;
    return (t == 'O' && !plates_held()) || (t == 'A' && !powered('A'));
}
void update_objects(float dt) {
    float k = 1 - powf(.75f, dt * 60);
    for (int i = 0; i < G.ncrates; i++) { Crate *c = &G.crates[i]; c->rx += (c->x - c->rx) * k; c->ry += (c->y - c->ry) * k; }
    if (tile_at(G.px, G.py) == '^' && spikes_out(G.px, G.py) && G.clock > G.inv) hurt("Ouch, spikes! -1 heart. Wait until they go down, then run.");
    int left = guards_left(); if (left < G.guards && !left) { sfx(SFX_GATE); say("The last guard is gone. The seal is broken!"); G.doing = 'E'; G.doingT0 = game_time(); }
    G.guards = left;
}

// ---------- drawing ----------
static void box(float x, float y, float w, float h, unsigned c) { DrawRectangleRec((Rectangle){x, y, w, h}, HEX(c)); }
void draw_gem(float x, float y, float s, Color c) {            // s: half of its width
    DrawPoly((Vector2){x, y}, 4, s, 0, c); DrawPoly((Vector2){x, y}, 4, s * .55f, 0, Fade(WHITE, .55f * c.a / 255));
}
void draw_star(float x, float y, float r, Color c) {
    for (int i = 0; i < 5; i++) {                              // five points: two triangles each, seen from the middle
        float a = (i * 72 - 90) * DEG2RAD, b = 36 * DEG2RAD; Vector2 m = {x, y}, tip = {x + cosf(a) * r, y + sinf(a) * r}, l = {x + cosf(a - b) * r * .45f, y + sinf(a - b) * r * .45f}, q = {x + cosf(a + b) * r * .45f, y + sinf(a + b) * r * .45f};
        DrawTriangle(m, q, tip, c); DrawTriangle(m, tip, l, c);
    }
}
static void door(float X, float Y, unsigned dark, unsigned light) { box(X + 1, Y + 1, 38, 38, dark); box(X + 4, Y + 4, 32, 32, light); box(X + 19, Y + 4, 2, 32, dark); }
void draw_ground_objects(double t) {
    double ms = t * 1000; bool held = plates_held(); int guards = guards_left();
    for (int y = 0; y < G.H; y++) for (int x = 0; x < MAP_W; x++) {
        char c = G.map[y][x]; float X = x * TILE, Y = y * TILE;
        switch (c) {
            case '~': case '=': case ',': {
                box(X, Y, TILE, TILE, G.lv->pool[0]);
                for (int i = 0; i < 3; i++) { float w = 10 + 4 * sinf(ms / 500 + x * 2 + i), px = X + 4 + fmodf(ms / 60 + x * 17 + i * 13, 24); DrawRectangleRec((Rectangle){px, Y + 7 + i * 12, w, 3}, Fade(HEX(G.lv->pool[1]), .6f)); }
                if (c == ',') { box(X + 3, Y + 3, 34, 34, 0x6e4520); box(X + 6, Y + 6, 28, 28, 0x8a5a2b); DrawLineEx((Vector2){X + 6, Y + 6}, (Vector2){X + 34, Y + 34}, 3, HEX(0x6e4520)); }
                if (c == '=') {
                    if (powered('=')) { for (int i = 0; i < 4; i++) { box(X + 3, Y + 1 + i * 10, 34, 8, 0x9b6b3a); box(X + 3, Y + 1 + i * 10, 34, 2, 0xc28d55); } }
                    else { DrawRectangleLinesEx((Rectangle){X + 4, Y + 2, 32, 36}, 2, Fade(HEX(0x7fd4ff), .35f + .2f * sinf(ms / 300))); box(X + 2, Y, 4, 6, 0x9b6b3a); box(X + 34, Y, 4, 6, 0x9b6b3a); }
                }
                break; }
            case '^': {
                bool up = spikes_out(x, y); box(X + 4, Y + 4, 32, 32, 0x2a2d38);
                for (int i = 0; i < 9; i++) { float px = X + 10 + i % 3 * 10, py = Y + 12 + i / 3 * 10; if (up) DrawTriangle((Vector2){px, py - 9}, (Vector2){px - 4, py + 3}, (Vector2){px + 4, py + 3}, HEX(0xd5dbe8)); else box(px - 2, py - 1, 4, 3, 0x6b7288); }
                break; }
            case 'o': { bool on = crate_at(x, y) || (G.px == x && G.py == y); box(X + 5, Y + 5, 30, 30, 0x2b3040); box(X + 8, Y + (on ? 9 : 6), 24, 24, on ? 0x4cd08a : 0xd9a441); break; }
            case 'O': if (held) { box(X, Y, 5, TILE, 0x6a7082); box(X + 35, Y, 5, TILE, 0x6a7082); } else { door(X, Y, 0x4a5062, 0x7c8398); box(X + 14, Y + 14, 12, 12, 0xd9a441); } break;
            case 'T': draw_arena_terminal(X, Y, numbered('T', x, y), t); break;
            case 'L': door(X, Y, 0x5a3b1a, 0x8a5a2b); box(X + 15, Y + 13, 10, 10, 0xf5c542); box(X + 18, Y + 17, 4, 9, 0x3b2f10); break;
            case 'E': if (guards) glow(X + 20, Y + 20, 30, HEX(0xb84dff), .35f); door(X, Y, 0x2c1640, 0x55307a); for (int i = 0; i < 3; i++) box(X + 9 + i * 9, Y + 17, 5, 5, i < guards ? 0xff4d4d : 0x4cd08a); break;
            case 'A': if (powered('A')) { box(X, Y, 5, TILE, 0x3d7fe0); box(X + 35, Y, 5, TILE, 0x3d7fe0); } else { door(X, Y, 0x1f3a66, 0x3d5f99); DrawRing((Vector2){X + 20, Y + 20}, 7, 10, 0, 360, 24, HEX(0xbfe6ff)); float a = ms / 900; DrawLineEx((Vector2){X + 20 - cosf(a) * 9, Y + 20 - sinf(a) * 9}, (Vector2){X + 20 + cosf(a) * 9, Y + 20 + sinf(a) * 9}, 3, HEX(0xbfe6ff)); } break;
            case '%': draw_wall(x, y); { Color k = Fade(BLACK, .55f); Vector2 p[5] = {{X + 12, Y + 4}, {X + 19, Y + 14}, {X + 14, Y + 22}, {X + 24, Y + 29}, {X + 21, Y + 37}}; for (int i = 0; i < 4; i++) DrawLineEx(p[i], p[i + 1], 2, k); DrawLineEx(p[1], (Vector2){X + 29, Y + 11}, 2, k); } break;
            case 'S': shadow(X, Y); box(X + 18, Y + 20, 5, 17, 0x6e4520); box(X + 6, Y + 6, 28, 18, 0x8a5a2b); box(X + 8, Y + 8, 24, 14, 0xc89a63); box(X + 11, Y + 11, 18, 2, 0x5a3b1a); box(X + 11, Y + 16, 13, 2, 0x5a3b1a); break;
            case 'v': case 'w': { bool on = c == 'w'; box(X + 9, Y + 26, 22, 9, 0x3a4152); DrawLineEx((Vector2){X + 20, Y + 28}, (Vector2){X + (on ? 30 : 10), Y + 11}, 5, HEX(0xaab3c8)); if (!on) glow(X + 10, Y + 11, 14, HEX(0xff6b6b), .5f + .3f * sinf(ms / 250)); DrawCircle(X + (on ? 30 : 10), Y + 11, 5, HEX(on ? 0x4cd08a : 0xff6b6b)); break; }
            case 'C': case 'Z': { bool o = c == 'Z'; shadow(X, Y); box(X + 9, Y + 17, 22, 16, 0x8a5a2b); box(X + 9, Y + (o ? 10 : 15), 22, 6, 0x6e4520); if (o) box(X + 11, Y + 17, 18, 5, 0x2b1a0c); else box(X + 18, Y + 20, 4, 6, 0xf5c542); break; }
            case 'F': { bool on = G.cpx == x && G.cpy == y; box(X + 11, Y + 6, 3, 30, 0xaab3c8); float w = 3 * sinf(ms / 220); DrawTriangle((Vector2){X + 14, Y + 6}, (Vector2){X + 14, Y + 21}, (Vector2){X + 31, Y + 13 + w}, HEX(on ? 0x4cd08a : 0x7a8299)); if (on) glow(X + 20, Y + 14, 22, HEX(0x4cd08a), .3f); break; }
            case 'g': case 'k': case 'h': {
                float b = Y + 19 + sinf(ms / 300 + x) * 3; shadow(X, Y); glow(X + 20, b, 24, HEX(c == 'g' ? 0x6ee7ff : c == 'k' ? 0xf5c542 : 0xff5a6e), .35f);
                if (c == 'g') draw_gem(X + 20, b, 11, HEX(0x3fc8f0));
                else if (c == 'k') { DrawRing((Vector2){X + 13, b}, 3, 7, 0, 360, 20, HEX(0xf5c542)); box(X + 19, b - 2, 14, 4, 0xf5c542); box(X + 26, b + 1, 3, 5, 0xf5c542); box(X + 31, b + 1, 3, 6, 0xf5c542); }
                else { Color r = HEX(0xff5a6e); DrawCircle(X + 15, b - 2, 6, r); DrawCircle(X + 25, b - 2, 6, r); DrawTriangle((Vector2){X + 9, b}, (Vector2){X + 20, b + 13}, (Vector2){X + 31, b}, r); }
                break; }
            case '|': if (!powered('|')) { float p = .6f + .3f * sinf(ms / 90 + x); glow(X + 20, Y + 20, 26, HEX(0xff3b5c), .35f); DrawRectangleRec((Rectangle){X, Y + 17, TILE, 6}, Fade(HEX(0xff3b5c), p)); DrawRectangleRec((Rectangle){X, Y + 19, TILE, 2}, Fade(WHITE, p)); }
                if (tile_at(x - 1, y) == '#') box(X, Y + 11, 5, 18, 0x4a5062);
                if (tile_at(x + 1, y) == '#') box(X + 35, Y + 11, 5, 18, 0x4a5062);
                break;
        }
        if (c && G.doing == (c == 'w' ? 'v' : c)) { float a = 1 - progress(t - G.doingT0, 1.6f); if (a > 0) glow(X + 20, Y + 20, 60, HEX(0x8affc0), a * .8f); }   // just switched on
    }
    for (int i = 0; i < G.ncrates; i++) {
        float X = G.crates[i].rx * TILE, Y = G.crates[i].ry * TILE; shadow(X, Y);
        box(X + 4, Y + 4, 32, 32, 0x6e4520); box(X + 7, Y + 7, 26, 26, 0xa06c38); DrawLineEx((Vector2){X + 7, Y + 7}, (Vector2){X + 33, Y + 33}, 4, HEX(0x6e4520)); DrawLineEx((Vector2){X + 33, Y + 7}, (Vector2){X + 7, Y + 33}, 4, HEX(0x6e4520)); box(X + 4, Y + 4, 32, 3, 0xc28d55);
    }
}

static const char *label(char c, int x, int y) {               // the name of a thing, or NULL
    if (crate_at(x, y)) return "Crate: push it";
    if (c >= '1' && c <= '4') {
        int i = c - '1', step = S.steps[G.level][i]; char p = G.lv->powers[i]; if (!step && !terminal_on(i)) return "No power";
        return step == 0 ? TextFormat("Terminal %d", i + 1) : step == 1 ? (p == '=' ? "Again: starts the bridge" : p == '|' ? "Again: stops the beams" : p == 'A' ? "Again: opens the vault" : "Bonus challenge") : step == 2 ? "Last challenge" : "Mastered";
    }
    switch (c) {
        case 'L': return "Needs a brass key";   case 'O': return plates_held() ? NULL : "Opens with the plates"; case 'o': return "Pressure plate"; case 'E': return "Guard door";
        case 'v': return "Lever";               case 'C': return "Chest";          case 'S': return "Sign";
        case 'A': return powered('A') ? NULL : TextFormat("Vault: terminal %d", source('A') + 1);
        case '=': return powered('=') ? NULL : TextFormat("Bridge: terminal %d", source('=') + 1);
        case '|': return powered('|') ? NULL : TextFormat("Beams: terminal %d", source('|') + 1);
        case 'T': return G.boss.shield && numbered('T', x, y) == G.boss.lamp ? "Break the shield!" : "Dark terminal";
        case '%': return "Cracked wall";        case 'k': return "Brass key";      case '*': return "World exit";
    }
    return NULL;
}
void draw_labels(double t) {                                   // only the closest thing gets a label, so the map stays calm
    if (G.cur >= 0 || G.won || G.titleOn) return;
    int bx = 0, by = 0; float best = 1.6f; const char *name = NULL;
    for (int y = G.py - 1; y <= G.py + 1; y++) for (int x = G.px - 1; x <= G.px + 1; x++) {
        char c = tile_at(x, y); if (!c || (x == G.px && y == G.py) || !label(c, x, y)) continue;
        float d = hypotf(x - G.px - G.aimx * .5f, y - G.py - G.aimy * .5f); if (d < best) { best = d; bx = x; by = y; }
    }
    if (best >= 1.6f) return;
    name = label(tile_at(bx, by), bx, by); int w = ui_width(name, 12) + 12, cx = bx * TILE + 20, y = by * TILE - 15 + (int)roundf(sinf(t * 4) * 1.5f);
    if (y + G.camy < 34) y += 58;                              // the bar at the top would hide it: show it below the thing
    if (cx < w / 2 + 4) cx = w / 2 + 4;
    if (cx > VIEW_W - w / 2 - 4) cx = VIEW_W - w / 2 - 4;
    DrawRectangleRounded((Rectangle){cx - w / 2, y, w, 18}, .4f, 5, Fade((Color){5, 6, 13, 255}, .8f)); center_text(name, cx, y + 2, 12, (Color){255, 226, 140, 255});
}
const char *objective(void) {
    if (G.arena) return boss_objective();
    for (int i = 0; i < 4; i++) if (!G.solved[i]) {
        if (terminal_on(i)) return TextFormat("Solve terminal %d", i + 1);
        char c = G.lv->needs[i]; return c == 'v' ? TextFormat("Find the lever for terminal %d", i + 1) : c == 'o' ? TextFormat("Hold the plates for terminal %d", i + 1) : TextFormat("Defeat %d guard%s for terminal %d", guards_left(), guards_left() == 1 ? "" : "s", i + 1);
    }
    return G.won ? "World complete!" : "Open the exit chest";
}
