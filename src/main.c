// C Quest (raylib): window, game loop, HUD, touch controls
#include "game.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Rectangle dst;                          // where the 800x440 virtual screen sits inside the window

static void compute_dst(void) {
    float sw = GetScreenWidth(), sh = GetScreenHeight(), s = fmaxf(.1f, fminf(sw / VIEW_W, sh / VIEW_H));
    dst = (Rectangle){roundf((sw - VIEW_W * s) / 2), roundf((sh - VIEW_H * s) / 2), VIEW_W * s, VIEW_H * s};
}
// Between begin_view and end_view, 800x440 positions are drawn at the window's full resolution (nothing is stretched)
static void begin_view(float x, float y) {
    float s = dst.width / VIEW_W;
    Camera2D cam = {.offset = {dst.x + x * s, dst.y + y * s}, .zoom = s};
    ui_view(s, cam.offset.x, cam.offset.y);
    BeginMode2D(cam);
}
static void end_view(void) { EndMode2D(); ui_view(1, 0, 0); }
void clip_view(Rectangle r) {                  // until EndScissorMode nothing is drawn outside r (r in 800x440 coordinates)
    float s = dst.width / VIEW_W; BeginScissorMode(dst.x + r.x * s, dst.y + r.y * s, r.width * s, r.height * s);
}
Vector2 virtual_mouse(void) {
    Vector2 m = GetMousePosition(); float s = dst.width / VIEW_W;
    return (Vector2){(m.x - dst.x) / s, (m.y - dst.y) / s};
}
static float lerpk(float k, float dt) { return 1 - powf(1 - k, dt * 60); }

// ---------- small UI helpers ----------
void center_text(const char *t, int cx, int y, int size, Color c) { ui_text(t, cx - ui_width(t, size) / 2, y, size, c); }
void center_bold(const char *t, int cx, int y, int size, Color c) { ui_bold(t, cx - ui_bold_width(t, size) / 2, y, size, c); }
static void draw_heart(int x, int y, Color c) {
    DrawCircle(x - 3, y, 4, c); DrawCircle(x + 3, y, 4, c);
    DrawTriangle((Vector2){x - 7, y + 1}, (Vector2){x, y + 9}, (Vector2){x + 7, y + 1}, c);
}
static void draw_hud(void) {
    int hearts = max_hearts(), level = hero_level(), from = xp_for(level), to = xp_for(level + 1);      // hero: level, hearts, keys, coins
    float gap = hearts > 8 ? 144.f / hearts : 18; int keys = 116 + hearts * gap;                               // many hearts stand closer together
    int boxes = G.arena ? GUARDIANS[G.level - LEVEL_COUNT].phases : 4, after = keys + boxes * 20;               // keys of a world, or phases of a fight
    const char *coins = TextFormat("%d", S.me.coins); int left = after + 24 + ui_width(coins, 12);
    DrawRectangleRounded((Rectangle){6, 6, left, 26}, .3f, 6, Fade((Color){5, 6, 13, 255}, .68f));
    ui_text(G.arena ? "Arena" : TextFormat("World %d", G.level + 1), 14, 11, 12, WHITE); ui_text(TextFormat("Lv %d", level), 68, 11, 12, (Color){159, 232, 255, 255});
    float full = level == MAX_HERO_LEVEL ? 1 : (float)(S.me.xp - from) / (to - from); DrawRectangle(14, 27, left - 16, 2, Fade(WHITE, .15f)); DrawRectangleRec((Rectangle){14, 27, (left - 16) * full, 2}, (Color){110, 200, 255, 255});
    draw_coin(after + 8, 17, 5); ui_text(coins, after + 17, 11, 12, (Color){255, 226, 140, 255});
    for (int i = 0; i < hearts; i++) draw_heart(114 + i * gap, 13, i < G.hearts ? (Color){255, 90, 110, 255} : (Color){85, 90, 112, 255});
    for (int i = 0; i < boxes; i++) {
        Rectangle r = {keys + i * 20, 9, 16, 16}; bool on = G.arena ? i < G.boss.phase + !G.boss.shield : G.solved[i];
        DrawRectangleRec(r, on ? (Color){255, 213, 74, 255} : (Color){43, 48, 66, 255});
        ui_text(TextFormat("%d", i + 1), (int)r.x + 5, (int)r.y + 3, 10, on ? (Color){59, 47, 16, 255} : (Color){138, 144, 168, 255});
    }
    const char *gems = TextFormat("%d/%d", bits(S.gems[G.level]), GEMS), *next = objective();         // gems, brass keys, and what to do next
    if (G.arena) { DrawRectangleRounded((Rectangle){left + 12, 6, ui_width(next, 12) + 24, 26}, .3f, 6, Fade((Color){5, 6, 13, 255}, .68f)); ui_text(next, left + 24, 13, 12, (Color){255, 226, 140, 255}); return; }
    int x = left + 26, w = 30 + ui_width(gems, 12) + (G.brass ? 44 : 0) + 14 + ui_width(next, 12) + 12;
    DrawRectangleRounded((Rectangle){left + 12, 6, w, 26}, .3f, 6, Fade((Color){5, 6, 13, 255}, .68f));
    draw_gem(x, 19, 7, (Color){63, 200, 240, 255}); ui_text(gems, x += 12, 13, 12, WHITE); x += ui_width(gems, 12) + 14;
    if (G.brass) {
        Color k = {245, 197, 66, 255}; DrawRing((Vector2){x + 4, 19}, 2, 5, 0, 360, 16, k); DrawRectangle(x + 8, 18, 9, 3, k); DrawRectangle(x + 14, 20, 2, 4, k);
        ui_text(TextFormat("%d", G.brass), x + 22, 13, 12, WHITE); x += 44;
    }
    ui_text(next, x, 13, 12, (Color){255, 226, 140, 255});
}
static void draw_news(double t) {              // achievements, new levels and new items slide in under the bar at the top (or under the results)
    float age, secs; if (G.titleOn || G.cur >= 0) { news_hold(); return; }      // not over a question
    const News *n = news_now(t, &age, &secs); if (!n) return;
    float in = ease_out(progress(age, .4f)), out = ease_in(progress(age - (secs - .4f), .4f)), a = in * (1 - out), y = (G.won ? 386 : 40) + (G.won ? 24 : -24) * (1 - in + out);
    const Gear *g = gear_by_id(n->gear); Color c = g ? rarity_color(g->rarity) : n->gear < 0 ? (Color){110, 200, 255, 255} : (Color){255, 213, 74, 255};
    int w = fmaxf(ui_bold_width(n->title, 14), ui_width(n->text, 12)) + 58, x = VIEW_W / 2 - w / 2;
    DrawRectangleRounded((Rectangle){x, y, w, 42}, .25f, 6, Fade((Color){24, 24, 34, 255}, .94f * a)); DrawRectangleRoundedLinesEx((Rectangle){x, y, w, 42}, .25f, 6, 1.5f, Fade(c, a));
    if (g && a > .7f) draw_gear_icon(g, x + 8, y + 7, 28, t);
    else if (n->gear < 0) { DrawTriangle((Vector2){x + 22, y + 8}, (Vector2){x + 11, y + 22}, (Vector2){x + 33, y + 22}, Fade(c, a)); DrawRectangleRec((Rectangle){x + 17, y + 22, 10, 11}, Fade(c, a)); }
    else if (!g) draw_star(x + 22, y + 21, 13, Fade(c, a));
    ui_bold(n->title, x + 44, (int)y + 5, 14, Fade((Color){255, 236, 180, 255}, a)); ui_text(n->text, x + 44, (int)y + 23, 12, Fade(WHITE, a));
}
static void draw_toast(double t) {
    float age = t - G.toastT0; if (!G.toast[0] || age > TOAST_SECS || G.titleOn) return;
    float in = ease_out(progress(t - G.toastIn, .45f)), out = ease_in(progress(age - (TOAST_SECS - .4f), .4f));
    float a = in * (1 - out), dy = (1 - in) * 26 + out * 14;      // slides up into place, drops away at the end
    char l1[320], l2[320] = ""; snprintf(l1, sizeof l1, "%s", G.toast);
    if (ui_width(l1, 14) > 740) {                         // split long messages in two lines
        int mid = (int)strlen(l1) / 2; char *sp = strchr(l1 + mid, ' ');
        if (sp) { *sp = 0; snprintf(l2, sizeof l2, "%s", sp + 1); }
    }
    int w = fmaxf(ui_width(l1, 14), ui_width(l2, 14)) + 24, h = l2[0] ? 44 : 26, y = !G.arena ? VIEW_H - h - 8 : G.py > 6 ? 38 : VIEW_H - h - 42;         // in a fight: above the bar of the guardian, and never over you
    DrawRectangleRounded((Rectangle){VIEW_W / 2 - w / 2, y + dy, w, h}, .3f, 6, Fade((Color){5, 6, 13, 255}, .74f * a));
    center_slide(l1, VIEW_W / 2, y + 6, 14, Fade(WHITE, a), dy);
    if (l2[0]) center_slide(l2, VIEW_W / 2, y + 24, 14, Fade(WHITE, a), dy);
}
static void draw_title_card(double t) {
    if (!G.titleOn) return;
    const float SECS = 2.3f; double age = t - G.titleT0; if (age >= SECS) { G.titleOn = false; return; }
    float out = ease_in(progress(age - (SECS - .4f), .4f)), a = 1 - out, up = -22 * out; int m = VIEW_H / 2;     // everything lifts away at the end
    float k1 = ease_out(progress(age - .08, .55f)), k2 = ease_out(progress(age - .45, .55f)), k3 = progress(age - .8, .4f);   // one after another
    DrawRectangle(0, 0, VIEW_W, VIEW_H, Fade((Color){5, 6, 13, 255}, .94f * a * progress(age + .1, .3f)));
    center_slide(G.arena ? "GUARDIAN" : TextFormat("WORLD %d", G.level + 1), VIEW_W / 2, m - 36, 16, Fade((Color){255, 213, 84, 255}, a * k1), up - 16 * (1 - k1));
    center_letters(G.lv->name, VIEW_W / 2, m - 14, 40, Fade(WHITE, a), age - .16, up);
    center_slide(G.lv->sub, VIEW_W / 2, m + 36, 16, Fade((Color){185, 180, 208, 255}, a * k2), up + 16 * (1 - k2));
    center_text("click or press Enter to skip", VIEW_W / 2, VIEW_H - 30, 12, Fade((Color){142, 137, 168, 255}, a * k3));
}

// ---------- touch / mouse controls (drawn on the real screen) ----------
typedef struct { Vector2 c; float r; } Circle;
static float ui_scale(void) { float s = GetScreenHeight() / 390.f; return s < .8f ? .8f : s > 1.6f ? 1.6f : s; }
static Circle joy_circle(void) { float s = ui_scale(), r = 66 * s; return (Circle){{20 * s + r, GetScreenHeight() - 20 * s - r}, r}; }
static Circle atk_circle(void) { float s = ui_scale(), r = 49 * s; return (Circle){{GetScreenWidth() - 22 * s - r, GetScreenHeight() - 28 * s - r}, r}; }
static Rectangle pause_rect(void) { float s = ui_scale(); return (Rectangle){GetScreenWidth() - 56 * s, 10 * s, 44 * s, 44 * s}; }
static Circle skill_circle(void) { float s = ui_scale(); Circle a = atk_circle(); return (Circle){{a.c.x - 34 * s, a.c.y - a.r - 42 * s}, 33 * s}; }        // only with the touch controls
static Rectangle side_rect(int k) {            // small buttons below the pause button, over the wall at the edge so they never hide a thing you need
    float s = dst.width / VIEW_W, top = fmaxf(pause_rect().y + pause_rect().height + 5, dst.y + 62 * s); return (Rectangle){dst.x + 762 * s, top + k * 42 * s, 36 * s, 36 * s};
}
static Rectangle quick_rect(void) { return side_rect(show_touch ? 0 : 1); }
#if defined(PLATFORM_ANDROID) || defined(PLATFORM_WEB)
bool show_touch = true;
#else
bool show_touch;                        // the joystick and Attack button stay hidden until the screen is touched
#endif
static Vector2 joy_vec; static bool joy_on, atk_held, skill_held, quick_held;

static void read_pointers(void) {
    joy_on = atk_held = skill_held = quick_held = false; joy_vec = (Vector2){0, 0};
    if (!show_touch) return;                               // hidden buttons do nothing
    Vector2 pts[10]; int n = 0;
    int tc = GetTouchPointCount();
    bool pressed = IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    if (!pressed && tc <= 1) tc = 0;                       // desktop reports a touch point even when nothing is pressed
    for (int i = 0; i < tc && n < 10; i++) pts[n++] = GetTouchPosition(i);
    if (!n && pressed) pts[n++] = GetMousePosition();
    Circle j = joy_circle(), a = atk_circle(), q = skill_circle();
    for (int i = 0; i < n; i++) {
        if (CheckCollisionPointCircle(pts[i], q.c, q.r)) { skill_held = true; continue; }
        Rectangle e = quick_rect(); if (CheckCollisionPointRec(pts[i], (Rectangle){e.x - 10, e.y - 6, e.width + 20, e.height + 12})) { quick_held = true; continue; }
        float dj = Vector2Distance(pts[i], j.c), da = Vector2Distance(pts[i], a.c);
        if (dj < j.r * 1.8f && !joy_on) { joy_on = true; Vector2 v = Vector2Subtract(pts[i], j.c); float l = Vector2Length(v), m = j.r - 8; if (l > m) v = Vector2Scale(v, m / l); joy_vec = v; }
        else if (da < a.r * 1.25f) atk_held = true;
    }
}
static void draw_joystick(void) {
    Circle j = joy_circle(), a = atk_circle(); float s = ui_scale();
    DrawCircleV(j.c, j.r, Fade(WHITE, .1f)); DrawRing(j.c, j.r - 2, j.r, 0, 360, 48, Fade(WHITE, .5f));
    Vector2 k = Vector2Add(j.c, joy_vec); DrawCircleV(k, 28 * s, Fade(WHITE, .42f)); DrawRing(k, 26 * s, 28 * s, 0, 360, 32, Fade(WHITE, .65f));
    DrawPoly(a.c, 8, a.r, 22.5f, Fade(WHITE, atk_held ? .55f : .4f)); DrawPoly(a.c, 8, a.r - 4, 22.5f, Fade((Color){40, 20, 90, 255}, atk_held ? .3f : .45f));
    center_text("Attack", a.c.x, a.c.y - 8 * s, 16 * s, WHITE);
}
static void draw_action(Rectangle r, float wait, const char *key) {            // the frame of a small button; wait: 1 just used, 0 ready
    DrawRectangleRounded(r, .25f, 6, Fade((Color){18, 20, 34, 255}, .82f));
    if (wait > 0) DrawRectangleRec((Rectangle){r.x + 3, r.y + 3 + (r.height - 6) * (1 - wait), r.width - 6, (r.height - 6) * wait}, Fade((Color){110, 120, 150, 255}, .45f));
    DrawRectangleRoundedLinesEx(r, .25f, 6, 2, Fade(wait > 0 ? GRAY : WHITE, .5f)); int size = r.height * .27f; ui_bold(key, r.x + r.width * .1f, r.y + r.height * .04f, size, Fade(WHITE, .8f));
}
static void draw_actions(void) {               // the ability and the consumable
    float wait = skill_left(); Color c = wait > 0 ? (Color){130, 136, 156, 255} : (Color){255, 226, 140, 255};
    if (show_touch) { Circle q = skill_circle(); DrawCircleV(q.c, q.r, Fade((Color){40, 20, 90, 255}, .5f)); if (wait > 0) DrawCircleSector(q.c, q.r, -90, -90 + 360 * wait, 32, Fade(BLACK, .4f)); DrawRing(q.c, q.r - 2, q.r, 0, 360, 36, Fade(WHITE, .5f)); draw_skill_icon(S.me.cls, q.c.x, q.c.y, q.r, c); }
    else { Rectangle r = side_rect(0); draw_action(r, wait, "Q"); draw_skill_icon(S.me.cls, r.x + r.width * .55f, r.y + r.height * .55f, r.width * .5f, c); }
    const Gear *g = gear_by_id(S.me.quick); Rectangle r = quick_rect(); int have = S.me.have[S.me.quick]; draw_action(r, 0, show_touch ? "" : "E"); if (!g) return;
    draw_gear_icon(g, r.x + r.width * .27f, r.y + r.height * .22f, r.width * .56f, GetTime()); if (!have) DrawRectangleRounded(r, .25f, 6, Fade((Color){18, 20, 34, 255}, .65f));
    const char *n = TextFormat("%d", have); int size = r.height * .3f; ui_bold(n, r.x + r.width * .92f - ui_bold_width(n, size), r.y + r.height * .64f, size, WHITE);
}
static void draw_controls(void) {
    if (G.cur >= 0 || G.won || menu_open()) return;        // hide while a quest box or a menu is open
    if (show_touch) draw_joystick();
    if (!G.titleOn) draw_actions();
    Rectangle p = pause_rect(); DrawRectangleRounded(p, .25f, 6, Fade((Color){40, 80, 200, 255}, .78f)); DrawRectangleRoundedLinesEx(p, .25f, 6, 2, Fade(WHITE, .5f));
    DrawRectangle(p.x + p.width * .34f, p.y + p.height * .28f, p.width * .11f, p.height * .44f, WHITE);
    DrawRectangle(p.x + p.width * .55f, p.y + p.height * .28f, p.width * .11f, p.height * .44f, WHITE);
}

// ---------- input ----------
static double lastStep;
static void handle_input(double t) {
    if (G.titleOn && (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))) G.titleOn = false;
    bool typing = G.cur >= 0;
    if (touch_used()) show_touch = true;
    if (!typing && IsKeyPressed(KEY_T)) show_touch = !show_touch;      // while typing, T is just a letter
    if (!typing && (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE))) open_pause();
    if (!typing && !G.paused && !G.won && IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), pause_rect())) open_pause();
    if (G.paused || typing) return;
    if (IsKeyPressed(KEY_R)) { start_level(G.level, true); return; }
    if (G.won && G.arena) { if (t - G.wonT0 > 1.5 && (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON))) after_fight(); return; }
    if (G.won && IsKeyPressed(KEY_B)) { if (guardian_open(G.level)) start_arena(G.level); else open_menu(SCR_LEVELS); return; }
    if (G.won && (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ENTER) || (t - G.wonT0 > 1.5 && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))) && G.level < LEVEL_COUNT - 1) { start_level(G.level + 1, false); return; }
    bool quick_was = quick_held; read_pointers();
    bool click = !show_touch && IsMouseButtonPressed(MOUSE_LEFT_BUTTON); Vector2 m = GetMousePosition();
    if (IsKeyPressed(KEY_Q) || skill_held || (click && CheckCollisionPointRec(m, side_rect(0)))) skill(t);
    if (IsKeyPressed(KEY_E) || (quick_held && !quick_was) || (click && CheckCollisionPointRec(m, quick_rect()))) use_quick();
    int dx = 0, dy = 0;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) dx = -1; else if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) dx = 1;
    else if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) dy = -1; else if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) dy = 1;
    if (!dx && !dy && Vector2Length(joy_vec) > 18 * ui_scale()) {            // joystick: strongest axis wins
        if (fabsf(joy_vec.x) > fabsf(joy_vec.y)) dx = joy_vec.x > 0 ? 1 : -1; else dy = joy_vec.y > 0 ? 1 : -1;
    }
    if (dx || dy) { if (t - lastStep > my_stats().step) { try_move(dx, dy); lastStep = t; } } else lastStep = 0;
    if (IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_F) || atk_held) attack(t);
}

// ---------- one frame ----------
static void update_view(float dt) {            // tall maps scroll up and down with the wizard
    float h = G.H * TILE, to = h <= VIEW_H ? (VIEW_H - h) / 2 : -Clamp(G.ry * TILE + 20 - VIEW_H / 2, 0, h - VIEW_H);
    G.camy = G.titleOn ? to : G.camy + (to - G.camy) * lerpk(.16f, dt);
}
static void update(double t, float dt) {
    if (menu_open()) { if (screen != SCR_GAME) update_sparks(dt); return; }
    hero_clock(dt);
    if (G.introPending && t >= G.introAt) { G.introPending = false; say(G.lv->intro); }
    G.rx += (G.px - G.rx) * lerpk(.22f, dt); G.ry += (G.py - G.ry) * lerpk(.22f, dt);
    if (G.cur < 0 && !G.won && !G.titleOn) {               // the world stands still while you read a question
        G.clock += dt;
        update_objects(dt); update_bugs(G.clock, dt); update_boss(dt); update_bolts(t, dt);
    }
    update_sparks(dt); update_view(dt);
    update_quest(t);
    G.shake *= powf(.86f, dt * 60); if (G.shake < .4f) G.shake = 0;
    if (G.flashA > 0) { G.flashA *= powf(.88f, dt * 60); if (G.flashA < .01f) G.flashA = 0; }
}

static void draw_frame(double t) {
    BeginDrawing();
    ClearBackground(HEX(0x05060d));
    float shx = (GetRandomValue(-100, 100) / 100.f) * G.shake / 2, shy = (GetRandomValue(-100, 100) / 100.f) * G.shake / 2;
    BeginScissorMode((int)dst.x, (int)dst.y, (int)ceilf(dst.width), (int)ceilf(dst.height));   // keep the shaking world inside its frame
    begin_view(shx, G.camy + shy); draw_world(t); end_view();
    EndScissorMode();

    begin_view(0, 0);
    if (screen == SCR_GAME) {
        if (G.flashA > 0) DrawRectangle(0, 0, VIEW_W, VIEW_H, Fade(G.flashC, G.flashA));
        draw_hud(); if (G.arena) draw_boss_bar(t);
        draw_toast(t);
        if (G.won && G.arena) draw_victory(t); else if (G.won) draw_results(t);
        draw_quest(); draw_news(t);
        draw_title_card(t);
    }
    if (menu_open()) draw_menu(GetTime());                 // menus keep moving while the game clock is stopped
    if (hero_screen()) draw_news(GetTime());
    end_view();
    draw_controls();
    EndDrawing();
}

int main(int argc, char **argv) {
    int startLevel = 0, shotFrames = 0, fight = 0; const char *shotFile = NULL; bool demo = false, direct = false;
    for (int i = 1; i < argc; i++) {                           // dev options: --level N (a world) --fight N (a guardian) --shot file frames --demo
        if (!strcmp(argv[i], "--level") && i + 1 < argc) { startLevel = atoi(argv[++i]) - 1; direct = true; }
        else if (!strcmp(argv[i], "--fight") && i + 1 < argc) { fight = atoi(argv[++i]); direct = true; }
        else if (!strcmp(argv[i], "--shot") && i + 2 < argc) { shotFile = argv[++i]; shotFrames = atoi(argv[++i]); }
        else if (!strcmp(argv[i], "--demo")) demo = direct = true;
    }
    if (startLevel < 0 || startLevel >= LEVEL_COUNT) startLevel = 0;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(960, 540, "C Quest");
    SetExitKey(KEY_NULL);                                      // Esc pauses instead of quitting
    SetTargetFPS(60);
    fonts_load(); sounds_load();
    save_load(!demo && !shotFile);                             // test runs never touch your saved progress
    if (fight > 0 && fight <= FIGHTS) start_arena(fight - 1);
    else if (direct) start_level(startLevel, false);                // --level and --demo skip the menu
    else { load_level(S.level); open_menu(SCR_MENU); }
    int frame = 0;
    while (!WindowShouldClose() && !quit_game) {
        compute_dst();
        double t = game_time(); float dt = fminf(GetFrameTime(), .1f);     // after a hiccup, nothing jumps
        if (demo) {                                            // scripted run used to test the game
            if (frame == 5) G.titleOn = false;
            if (frame == 20 || frame == 28 || frame == 36 || frame == 52) try_move(0, -1);
            if (frame == 44) try_move(1, 0);
            if (frame == 70) { strcpy(G.input, quest_at(0)->answer); G.inlen = (int)strlen(G.input); submit_answer(t); }
            if (frame == 140) close_quest();
            if (frame == 150) { G.aimx = 1; G.aimy = 0; G.face = 1; attack(t); }
        }
        if (demo && frame == 240) printf("DEMO solved=%d hearts=%d px=%d py=%d cur=%d\n", G.solved[0], G.hearts, G.px, G.py, G.cur);
        if (menu_open()) update_menu(); else handle_input(t);
        t = game_time();                                       // the menu may just have resumed or restarted the game
        update(t, dt);
        draw_frame(t);
        frame++;
        if (shotFile && frame == shotFrames) { TakeScreenshot(shotFile); break; }
    }
    save_write();                                              // keep the experience and coins of the last few bugs
    fonts_unload(); sounds_unload();
    CloseWindow();
    return 0;
}
