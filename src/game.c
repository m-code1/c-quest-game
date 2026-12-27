// Game rules: loading levels, moving, getting hurt, safe respawn spots
#include "game.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

Game G;

static const int CP_LINEAR[4][2] = {{2,5},{6,3},{11,3},{16,3}};     // respawn points per room
static const int CP_CROSS[3][2]  = {{3,5},{9,4},{15,5}};
static void main_checkpoint(void) { if (G.lv->cross == 2) return;            // walking into a main room makes its spot the checkpoint (flags do the same in the caves)
    int r = room_of(G.px, G.py); if (!main_room(r)) return;
    const int *c = G.lv->cross ? CP_CROSS[r > 2 ? 2 : r] : CP_LINEAR[r > 3 ? 3 : r];
    G.cpx = c[0]; G.cpy = c[1];
}

// ---------- game clock ----------
static double pausedAt, pausedFor;             // when the pause began, seconds spent paused so far
double game_time(void) { return (G.paused ? pausedAt : GetTime()) - pausedFor; }
void set_pause(bool on) {
    if (on && !G.paused) pausedAt = GetTime();
    if (!on && G.paused) pausedFor += GetTime() - pausedAt;
    G.paused = on;
}

void say(const char *msg) {
    double t = game_time();
    if (strcmp(G.toast, msg) || t - G.toastT0 > TOAST_SECS) G.toastIn = t;      // repeating a message does not slide it in again
    snprintf(G.toast, sizeof G.toast, "%s", msg); G.toastT0 = t;
}

void load_level(int n) {
    const LevelDef *lv = n < LEVEL_COUNT ? &LEVELS[n] : arena_level(n - LEVEL_COUNT);
    set_pause(false);                           // keeps the clock right when restarting from the pause menu
    memset(&G, 0, sizeof G);                    // fresh state (bgTex is kept separately)
    G.level = n; G.lv = lv; G.H = lv->rows;
    for (int y = 0; y < lv->rows; y++) { strncpy(G.map[y], lv->map[y], MAP_W); G.map[y][MAP_W] = 0; }
    G.px = lv->sx; G.py = lv->sy; G.rx = G.px; G.ry = G.py; main_checkpoint();
    G.face = 1; G.aimx = 1; G.aimy = 0; G.hearts = max_hearts(); G.cur = -1; G.lastAtk = -1000; G.skillAt = -1;
    G.nbugs = lv->nbugs; int tough = 10 + 2 * n;               // a new wizard hits for 10, and every level adds 1
    for (int i = 0; i < lv->nbugs; i++) {
        const BugDef *d = &lv->bugs[i];
        G.bugs[i] = (Bug){d->x, d->y, d->x, d->y, d->lo, d->hi, d->dir, d->x, d->y, d->type, d->axis, d->speed, 0, 0, true, false, tough, tough, d->guard, d->hp > 1, -1, false};
        if (d->hp > 1) G.bugs[i].hp = G.bugs[i].maxhp = tough * d->hp;
    }
    for (int i = 0; i < MAX_FOG; i++) G.fogA[i] = 1;
    for (int i = 0; i < DUST_COUNT; i++)
        G.dust[i] = (Dust){GetRandomValue(0, VIEW_W), GetRandomValue(0, lv->rows * TILE), .2f + GetRandomValue(0, 500) / 1000.f, GetRandomValue(0, 6000) / 1000.f};
    objects_load();
    G.titleOn = true; G.titleT0 = game_time();
    G.introPending = true; G.introAt = game_time() + 2.4;
    build_background();
}

void start_level(int n, bool fresh) {
    if (n >= LEVEL_COUNT) { start_arena(n - LEVEL_COUNT); return; }
    if (fresh && S.keys[n]) new_run(n);                                // nothing answered yet? then keep the same questions
    if (!S.keys[n]) S.time[n] = S.mistakes[n] = 0;
    load_level(n);
    G.clock = S.time[n];
    for (int i = 0; i < 4; i++) G.solved[i] = S.keys[n] >> i & 1;      // gates you already opened stay open
    S.level = n; if (S.unlocked < n + 1) S.unlocked = n + 1;
    save_write();
}

// ---------- safe respawn spots ----------
static bool on_patrol(int x, int y) {          // does a bug walk back and forth over this tile?
    for (int i = 0; i < G.nbugs; i++) {
        const Bug *b = &G.bugs[i]; if (b->type == BUG_CHASE) continue;
        if (b->axis == 'x' ? y == b->hy && x >= b->lo && x <= b->hi : x == b->hx && y >= b->lo && y <= b->hi) return true;
    }
    return false;
}
static int chaser_steps(int x, int y) {        // steps to the closest living chaser
    int best = 99;
    for (int i = 0; i < G.nbugs; i++) {
        const Bug *b = &G.bugs[i]; if (b->type != BUG_CHASE || b->dead) continue;
        int d = abs(b->x - x) + abs(b->y - y); if (d < best) best = d;
    }
    return best;
}
static void safe_spot(int *x, int *y) {        // move a checkpoint to the closest tile where no bug can hit you at once
    static const int dir[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    int q[MAP_W * MAP_MAX_H][2] = {{*x, *y}}, n = 1; bool seen[MAP_MAX_H][MAP_W] = {{0}}; seen[*y][*x] = true;
    for (int i = 0; i < n; i++) for (int d = 0; d < 4; d++) {          // every floor tile of the room, closest first
        int nx = q[i][0] + dir[d][0], ny = q[i][1] + dir[d][1];
        if (floor_tile(nx, ny) && !seen[ny][nx]) { seen[ny][nx] = true; q[n][0] = nx; q[n][1] = ny; n++; }
    }
    for (int gap = 3; gap >= 0; gap--) for (int i = 0; i < n; i++)     // stay 3 steps from chasers if possible
        if (!on_patrol(q[i][0], q[i][1]) && chaser_steps(q[i][0], q[i][1]) >= gap) { *x = q[i][0]; *y = q[i][1]; return; }
}

static bool shielded(void) {                   // does something stop this bite?
    bool wall = G.clock < G.wall, stone = !wall && G.stone; if (!wall && !stone && GetRandomValue(0, 99) >= my_stats().defense) return false;
    if (stone) G.stone = false;
    if (!wall) { S.me.blocks++; G.inv = G.clock + 1.2; }
    add_note(G.rx * TILE + 20, G.ry * TILE - 10, "Blocked!", HEX(0x9fd0ff)); sfx(SFX_PUSH); return true;
}
void hurt(const char *msg) {
    if (shielded()) return;
    sfx(SFX_HURT);
    G.hearts--; G.inv = G.clock + 1.2; G.shake = 14; G.flashC = HEX(0xff3b3b); G.flashA = .42f;
    if (G.hearts <= 0) { out_of_hearts(); return; }
    if (G.arena) { G.inv = G.clock + 1.5; say(msg); return; }                  // in a fight you stay where you are
    G.px = G.cpx; G.py = G.cpy; safe_spot(&G.px, &G.py); G.rx = G.px; G.ry = G.py;
    say(msg);
}

void try_move(int dx, int dy) {
    if (G.cur >= 0 || G.won || G.titleOn || G.paused) return;
    int nx = G.px + dx, ny = G.py + dy; char ch = tile_at(nx, ny);
    if (!ch || ch == '#') return;
    if (dx) { G.face = dx; G.aimx = dx; G.aimy = 0; } else { G.aimx = 0; G.aimy = dy; }
    if (ch >= '1' && ch <= '4') {
        int i = ch - '1', step = S.steps[G.level][i];
        if (terminal_on(i) || step) open_quest(i); else { sfx(SFX_WRONG); say(TextFormat("Terminal %d has no power. %s.", i + 1, G.lv->needs[i] == 'v' ? "Find its lever" : G.lv->needs[i] == 'o' ? "Hold down every pressure plate" : "Defeat the guards")); }
        return;
    }
    if (ch >= 'a' && ch <= 'd' && !G.solved[ch - 'a']) { sfx(SFX_WRONG); say(TextFormat("Locked. Solve terminal %d first.", ch - 'a' + 1)); return; }
    if (ch == '*') {
        for (int i = 0; i < 4; i++) if (!G.solved[i]) { sfx(SFX_WRONG); say(TextFormat("The chest needs key %d.", i + 1)); return; }
        G.won = true; G.wonT0 = game_time(); sfx(SFX_WIN);
        on_event(EV_FINISH);
    } else if (!use_object(nx, ny, dx, dy)) return;
    G.px = nx; G.py = ny; main_checkpoint(); step_on(nx, ny);
}
