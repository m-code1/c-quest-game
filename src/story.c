// The story: a few pages at the start, one chapter for every core, and the ending with your certificate
#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { CHAPTERS = 6, PAGES = 4 };
typedef struct { const char *title, *page[PAGES]; } Chapter;           // edit me: $n is the name of the player. A page that starts with > is said by Old Linker
static const Chapter BOOK[CHAPTERS] = {
    {"The broken Compiler", {
        "Every world in this land runs on C. Deep below them hums the Great Compiler, which turns written words into bridges, doors and light.",
        "One night the Null King crept in. He pointed everything at nothing. The Compiler broke, and its cores flew apart: Syntax, Logic, Memory and Flow.",
        "Bugs crawled out of the cracks. Now a guardian sits on every core, behind a shield that no sword and no spell can break.",
        ">A shield like that is only a broken program, $n. Fix the program, and the shield falls. Learn C, and you will be strong enough." }},
    {"The Core of Syntax", {
        "The slime bursts, and a green core rolls to your feet. Far below, the first lights of the Compiler blink.",
        ">Printing, variables, loops, decisions. That is how every program begins. Feel the core beat: it gives you one more heart." }},
    {"The Core of Logic", {
        "The ogre runs one step too far, into the wall, and does not get up again. The blue core is yours, and the lifts in the caves start to move.",
        ">Arrays, functions, text. Remember the ogre: whoever starts to count at 0 must stop one earlier. Its core makes your hits stronger." }},
    {"The Core of Memory", {
        "The loop breaks. For the first time in years the castle is quiet, and the purple core hangs still in the air.",
        ">You know where things live now, and how to leave a loop in time. Its core shows you where a hit hurts most." }},
    {"The Core of Flow", {
        "The dragon reached for memory that was not its own, and fell. The orange core cools down in your hands.",
        ">With this one the Compiler can choose again, and listen. Only one is left, $n. The Null King waits above the clouds, and he knows you are coming." }},
    {"The Great Compiler wakes", {
        "\"You cannot hit nothing,\" said the Null King. But you had checked your pointers. His crown falls, and behind it there is nobody.",
        "The cores slide back into their places. The Great Compiler hums, reads the world from the first line to the last, and finds 0 errors.",
        ">I have linked programs for a thousand years, and never seen it wake for a beginner. But you are no beginner any more, $n.",
        "" }},                                 // the last page is the certificate
};
static int chapter, page, last; static StoryEnd then; static double turnedAt;
static const Color GOLD_ = {255, 213, 74, 255}, SOFT = {185, 180, 208, 255}, DARK = {5, 6, 13, 255}, GREEN_ = {76, 208, 138, 255};
static const Rectangle NEXT = {604, 392, 160, 34}, SKIP = {36, 392, 120, 34};

static bool known(int c) { return c == 0 || S.me.cores >> (c - 1) & 1; }
static int pages(int c) { int n = 0; while (n < PAGES && BOOK[c].page[n]) n++; return n; }
void open_story(int c, StoryEnd end) {
    chapter = c < 0 ? 0 : c; last = chapter; if (c < 0) for (int i = 0; i < CHAPTERS; i++) if (known(i)) last = i;
    page = 0; then = end; turnedAt = GetTime(); S.me.story |= 1 << chapter; screen = SCR_STORY; save_write();
}
static void close_book(void) {
    if (then == TO_GAME) { screen = SCR_GAME; start_level(S.level, false); } else open_menu(then == TO_WORLDS ? SCR_LEVELS : SCR_MENU);
}
static void turn(int by) {
    page += by; turnedAt = GetTime(); sfx(SFX_CLICK);
    if (page < 0) { page = 0; return; }
    if (page < pages(chapter)) return;
    do chapter++; while (chapter <= last && !known(chapter));
    page = 0; if (chapter > last) { chapter = last; close_book(); } else S.me.story |= 1 << chapter;
}
void after_fight(void) { int n = G.level - LEVEL_COUNT; if (!(S.me.story >> (n + 1) & 1)) open_story(n + 1, TO_WORLDS); else open_menu(SCR_LEVELS); }
void update_story(void) {
    bool click = IsMouseButtonPressed(MOUSE_LEFT_BUTTON), skip = IsKeyPressed(KEY_ESCAPE) || (click && CheckCollisionPointRec(virtual_mouse(), SKIP));
    if (skip) { sfx(SFX_CLICK); close_book(); }
    else if (click || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) turn(1);
    else if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) turn(-1);
}

// ---------- pictures ----------
static void box(float x, float y, float w, float h, unsigned c) { DrawRectangleRec((Rectangle){x, y, w, h}, HEX(c)); }
static void draw_linker(float x, float y, float s, double t) {         // an old owl with glasses. x, y: middle and feet
    static const char *A[13] = {"o......", "o2o.ooo", "o22o222", "o2yyyo1", "oywwwy1", "oyweeyy", "oywwwy1", "o2yyy1g", "o211133", "o213131", "o211313", ".o21131", "..oogoo"};
    bool blink = fmod(t, 3.7) < .15;
    for (int j = 0; j < 13; j++) for (int i = 0; i < 14; i++) {
        char c = A[j][i > 6 ? 13 - i : i]; if (c == '.') continue; if (blink && (c == 'w' || c == 'e')) c = '1';
        DrawRectangleRec((Rectangle){x - 7 * s + i * s, y - 13 * s + j * s, s + .3f, s + .3f}, c == 'o' ? HEX(0x0d0718) : c == '1' ? HEX(0x9a6b45) : c == '2' ? HEX(0xc99a6b) : c == '3' ? HEX(0x6e4520) : c == 'y' ? HEX(0xffd54a) : c == 'w' ? WHITE : c == 'e' ? HEX(0x101018) : HEX(0xff9f43));
    }
}
static void draw_compiler(float x, float y, int cores, bool on, double t) {       // the machine: a tower with a screen and a place for every core. x, y: middle and ground
    box(x - 86, y - 14, 172, 14, 0x232a3a); box(x - 70, y - 150, 140, 138, 0x2f3a52); box(x - 70, y - 150, 140, 5, 0x55648a); box(x - 58, y - 138, 116, 62, 0x070d12);
    if (on) for (int i = 0; i < 5; i++) { float w = 30 + (i * 37 + (int)(t * 2) * 13) % 62; box(x - 50 + (i % 3) * 6, y - 131 + i * 11, w, 5, i % 2 ? 0x4cff9a : 0x6fd3f0); }
    else if ((int)(t * 1.5) % 2) { center_bold("ERROR", x, y - 116, 16, HEX(0xff5a5a)); }
    if (!on) { DrawLineEx((Vector2){x + 20, y - 138}, (Vector2){x + 4, y - 108}, 2, HEX(0x55648a)); DrawLineEx((Vector2){x + 4, y - 108}, (Vector2){x + 30, y - 78}, 2, HEX(0x55648a)); }
    for (int i = 0; i < 4; i++) { float cx = x - 45 + i * 30, cy = y - 46; DrawCircle(cx, cy, 13, HEX(0x141a28)); if (cores >> i & 1) draw_core(cx, cy, 9, i, t); }
    if (on) glow(x, y - 90, 170, HEX(0x4cff9a), .22f + .05f * sinf(t * 3));
}
static void draw_hero_here(float x, float y, float s, int face, bool cheer, double t) { Look me = my_look(); draw_hero_big(&me, (Pose){.t = t, .face = face, .won = cheer, .sinceAtk = 9}, x, y, s); }
static void draw_scene(double t) {             // the upper part of the screen, 800 x 248
    float age = t - turnedAt; int c = chapter; const LevelDef *lv = &LEVELS[c ? c - 1 : 0]; bool end = c == CHAPTERS - 1;
    DrawRectangleGradientV(0, 0, VIEW_W, 210, c == 0 ? HEX(0x120d26) : end ? HEX(0x1b2a4a) : HEX(lv->wall[0]), c == 0 ? HEX(0x2a1f4a) : end ? HEX(0x4a5f8f) : HEX(lv->floor[0][0]));
    for (int i = 0; i < 46; i++) { float x = (i * 173) % 800, y = (i * 97) % 200; DrawRectangle(x, y, 2, 2, Fade(WHITE, .25f + .25f * sinf(t * 2 + i))); }
    box(0, 208, VIEW_W, 40, c == 0 ? 0x1a1430 : end ? 0x2b3a5a : lv->wall[0]); box(0, 208, VIEW_W, 3, c == 0 ? 0x3a2f60 : end ? 0x5f78a8 : lv->detail[0]);
    if (c == 0) {
        int left = page == 0 ? 15 : 0; draw_compiler(400, 208, left, page == 0, t);
        if (page == 1) { for (int i = 0; i < 4; i++) { float k = ease_out(progress(age - .4f, 1.4f)), a = -PI * (.12f + i * .25f); draw_core(355 + i * 30 + cosf(a) * 260 * k, 162 + sinf(a) * 130 * k, 11, i, t); } draw_guardian(4, 640, 206, 5, t, BLANK); }
        if (page == 2) for (int i = 0; i < 4; i++) { float x = i < 2 ? 110 + i * 140 : 550 + (i - 2) * 140; draw_guardian(i, x, 206, 5, t, BLANK); draw_core(x, 88 + sinf(t * 2 + i) * 4, 12, i, t); }
        if (page == 3) { draw_linker(250, 208, 6, t); draw_hero_here(560, 206, 3, -1, false, t); }
    } else if (!end) {
        draw_compiler(660, 208, (1 << c) - 1, false, t); draw_hero_here(400, 206, 3.4f, 1, true, t); draw_core(400, 40 + sinf(t * 2) * 5, 20, c - 1, t);
        if (page == 0) draw_guardian(c - 1, 150, 206, 4, 0, Fade(HEX(0x0a0a14), .75f)); else draw_linker(150, 208, 6, t);
    } else {
        draw_compiler(400, 208, page ? 15 : 0, page > 0, t); draw_hero_here(600, 206, 3.2f, -1, page > 0, t);
        if (page == 0) { float k = ease_in(progress(age - .5f, 1.6f)); draw_guardian(4, 200, 206, 5, 0, Fade(HEX(0x0a0a14), 1 - k)); draw_core(200, 60 + 100 * k, 18, 4, t); } else draw_linker(190, 208, 6, t);
        if (page) for (int i = 0; i < 40; i++) { float k = fmodf(t * .35f + i * .137f, 1); static const unsigned col[5] = {0x4cd08a, 0x6fb3ff, 0xc07aff, 0xff8a3a, 0xffd54a}; DrawRectanglePro((Rectangle){(i * 211) % 800 + sinf(t * 2 + i) * 12, k * 215, 6, 6}, (Vector2){3, 3}, t * 120 + i * 40, Fade(HEX(col[i % 5]), .85f)); }
    }
}
static void draw_certificate(double t) {
    int solved = solved_total(), secs = S.me.seconds; float k = ease_out(progress(t - turnedAt, .6f)); Rectangle r = {110, 26 + 20 * (1 - k), 580, 348};
    glow(400, 200, 420, GOLD_, .2f); DrawRectangleRounded(r, .05f, 8, HEX(0xf6ecd2)); DrawRectangleRoundedLinesEx((Rectangle){r.x + 10, r.y + 10, r.width - 20, r.height - 20}, .04f, 8, 3, HEX(0xb8862b)); Color ink = HEX(0x3b2f10), soft = HEX(0x7a6430);
    center_bold("C QUEST", 400, r.y + 26, 18, soft); center_bold("Hero of C", 400, r.y + 50, 34, ink); center_text("This is to say that", 400, r.y + 98, 14, soft); center_bold(S.me.name, 400, r.y + 118, 26, HEX(0x1f6b45));
    center_text("won back all five cores and woke the Great Compiler,", 400, r.y + 156, 15, ink); center_text("by reading, writing and repairing real C.", 400, r.y + 176, 15, ink);
    const char *line = TextFormat("Level %d %s     %d of %d challenges     %d topics mastered", hero_level(), HEROES[S.me.cls].name, solved, LEVEL_COUNT * 12, mastered_total()); center_text(line, 400, r.y + 212, 13, soft);
    center_text(TextFormat("%d practice tasks     %d bugs defeated     %d h %d min of adventure", S.me.tasks, S.kills, secs / 3600, secs / 60 % 60), 400, r.y + 232, 13, soft);
    for (int i = 0; i < 5; i++) draw_core(340 + i * 30, r.y + 276, 11, i, t);
    Look me = my_look(); draw_hero_big(&me, (Pose){.t = t, .face = 1, .sinceAtk = 9}, 168, r.y + 328, 1.6f); draw_linker(636, r.y + 328, 4, t);
    center_text(solved < LEVEL_COUNT * 12 || mastered_total() < TOPIC_COUNT ? "There is still more C to master. See you in the worlds!" : "You have mastered everything here. Now write a program of your own!", 400, r.y + 304, 12, soft);
}
static void center_wrapped(const char *s, int y, int w, int size, Color c, float dy) {           // like draw_wrapped, every line in the middle
    char line[400] = "", more[400];
    while (*s) {
        int n = strcspn(s, " "); snprintf(more, sizeof more, "%s%s%.*s", line, line[0] ? " " : "", n, s);
        if (line[0] && ui_width(more, size) > w) { center_slide(line, VIEW_W / 2, y, size, c, dy); y += size + 7; snprintf(line, sizeof line, "%.*s", n, s); } else snprintf(line, sizeof line, "%s", more);
        s += n; while (*s == ' ') s++;
    }
    center_slide(line, VIEW_W / 2, y, size, c, dy);
}
void draw_story(double t) {
    const char *text = BOOK[chapter].page[page]; bool paper = chapter == CHAPTERS - 1 && page == PAGES - 1; float age = t - turnedAt; DrawRectangle(0, 0, VIEW_W, VIEW_H, DARK);
    if (paper) draw_certificate(t);
    else {
        draw_scene(t); DrawRectangle(0, 248, VIEW_W, VIEW_H - 248, HEX(0x12141d)); DrawRectangle(0, 248, VIEW_W, 2, Fade(GOLD_, .5f)); center_bold(BOOK[chapter].title, VIEW_W / 2, 262, 20, GOLD_);
        char out[400]; int n = 0; bool owl = text[0] == '>'; for (const char *s = text + owl; *s && n < 380; s++) if (s[0] == '$' && s[1] == 'n') { n += snprintf(out + n, sizeof out - n, "%s", S.me.name); s++; } else out[n++] = *s;
        out[n] = 0; float k = ease_out(progress(age - .1f, .5f)); if (owl) center_text("Old Linker", VIEW_W / 2, 292, 14, Fade(GREEN_, k)); center_wrapped(out, owl ? 314 : 304, 620, 16, Fade(owl ? HEX(0xe8ffe8) : HEX(0xecebe6), k), 10 * (1 - k));
    }
    int all = pages(chapter); for (int i = 0; i < all; i++) DrawCircle(VIEW_W / 2 - (all - 1) * 8 + i * 16, 409, 4, i == page ? GOLD_ : Fade(SOFT, .4f));
    bool done = page == all - 1 && chapter == last; draw_box(SKIP, CheckCollisionPointRec(virtual_mouse(), SKIP)); center_text("Skip  [Esc]", SKIP.x + SKIP.width / 2, SKIP.y + 9, 14, SOFT);
    draw_box(NEXT, true); center_text(done ? "Continue  [Enter]" : "Next  [Enter]", NEXT.x + NEXT.width / 2, NEXT.y + 9, 14, WHITE);
}
