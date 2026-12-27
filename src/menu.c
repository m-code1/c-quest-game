// Start menu, world selection, achievements, pause menu and the card after finishing a world
#include "game.h"
#include <math.h>
#include <stdio.h>

Screen screen;                                 // which screen is showing (the pause menu is SCR_GAME with G.paused)
bool quit_game;

typedef enum { ACT_PLAY, ACT_LEVELS, ACT_HERO, ACT_SOUND, ACT_QUIT, ACT_BADGES, ACT_PICK, ACT_BACK, ACT_RESUME, ACT_RESTART, ACT_MENU, ACT_FIGHT, ACT_STORY } Action;
typedef struct { Rectangle r; Action act; int level; char label[40]; } Item;
static int focus;                              // the item chosen with the keyboard or mouse
static int world;                              // world selection: the world that the box below tells about
static bool fromHero;                          // achievements: opened from the profile?
static double openedAt;                        // when this menu appeared (starts its text animation)
static float lift[MAX_LEVELS];                 // 0 to 1: how far a world card has come forward
static int refused; static double refusedAt = -9;             // a locked card shakes when it is chosen

static const Color DARK = {5, 6, 13, 255}, PANEL = {30, 34, 43, 255}, BOX = {20, 22, 28, 255}, LINE = {90, 98, 120, 255};
static const Color GREEN_ = {76, 208, 138, 255}, GOLD_ = {255, 213, 74, 255}, SOFT = {185, 180, 208, 255}, DIM = {120, 126, 150, 255};

bool menu_open(void) { return screen != SCR_GAME || G.paused; }
void open_menu(Screen s) { screen = s; fromHero = false; set_pause(false); focus = world = s == SCR_LEVELS ? S.level : 0; openedAt = GetTime(); }
void open_pause(void) { set_pause(true); focus = 0; openedAt = GetTime(); }
void open_badges(void) { screen = SCR_BADGES; fromHero = true; focus = 0; openedAt = GetTime(); }
void leave_menu(void) { if (G.paused) { screen = SCR_GAME; open_pause(); } else open_menu(SCR_MENU); }      // the game is still paused behind the hero screens

// ---------- what is on each screen ----------
static void add(Item *it, int *n, Rectangle r, Action act, int level, const char *label) {
    Item *i = &it[(*n)++]; i->r = r; i->act = act; i->level = level; snprintf(i->label, sizeof i->label, "%s", label);
}
static int build(Item *it) {
    int n = 0; const char *sound = S.sound ? "Sound: On" : "Sound: Off";
    if (screen == SCR_MENU) {
        bool fresh = !S.level && !S.keys[0] && !S.done[0], again = S.done[S.level] && !S.keys[S.level];
        const char *play = fresh ? "Play" : again ? TextFormat("Play again: World %d", S.level + 1) : TextFormat("Continue: World %d", S.level + 1);
        const Action act[] = {ACT_PLAY, ACT_LEVELS, ACT_HERO, ACT_STORY, ACT_BADGES, ACT_SOUND, ACT_QUIT}; const char *label[] = {play, "Worlds and guardians", "My hero", "Story", "Achievements", sound, "Quit"};
        for (int i = 0; i < 7; i++) add(it, &n, (Rectangle){270, 132 + i * 35, 260, 31}, act[i], 0, label[i]);
    } else if (screen == SCR_LEVELS) {         // cards, 5 in a row
        int rows = (LEVEL_COUNT + 4) / 5; float h = rows == 1 ? 194 : (194.f - 12 * (rows - 1)) / rows;
        for (int i = 0; i < LEVEL_COUNT; i++)
            add(it, &n, (Rectangle){36 + (i % 5) * 148, 72 + (i / 5) * (h + 12), 136, h}, ACT_PICK, i, LEVELS[i].name);
        add(it, &n, (Rectangle){174, 390, 280, 36}, ACT_FIGHT, world, TextFormat("%s: %s", S.me.cores >> world & 1 ? "Fight again" : "Fight", GUARDIANS[world].name));
        add(it, &n, (Rectangle){466, 390, 160, 36}, ACT_BACK, 0, "Back  [Esc]");
    } else if (screen == SCR_BADGES) add(it, &n, (Rectangle){320, 390, 160, 36}, ACT_BACK, 0, "Back  [Esc]");
    else {
        add(it, &n, (Rectangle){290, 136, 220, 38}, ACT_RESUME, 0, "Resume  [P]");
        add(it, &n, (Rectangle){290, 181, 220, 38}, ACT_HERO, 0, "My hero");
        add(it, &n, (Rectangle){290, 226, 220, 38}, ACT_RESTART, 0, G.arena ? "Restart fight  [R]" : "Restart world  [R]");
        add(it, &n, (Rectangle){290, 271, 220, 38}, ACT_SOUND, 0, sound);
        add(it, &n, (Rectangle){290, 316, 220, 38}, ACT_MENU, 0, "Main menu");
    }
    return n;
}

// ---------- input ----------
static void activate(Action act, int level) {
    if (act == ACT_PICK && level >= S.unlocked) { sfx(SFX_WRONG); refused = level; refusedAt = GetTime(); return; }    // still locked
    if (act == ACT_FIGHT && !guardian_open(level)) { sfx(SFX_WRONG); refusedAt = GetTime(); refused = -1; return; }
    switch (act) {
        case ACT_PLAY:    if (!(S.me.story & 1)) { open_story(0, TO_GAME); break; }      // the story begins, once
                          screen = SCR_GAME; start_level(S.level, false); break;
        case ACT_FIGHT:   screen = SCR_GAME; start_arena(level); break;
        case ACT_STORY:   open_story(-1, TO_MENU); break;
        case ACT_PICK:    screen = SCR_GAME; start_level(level, false); break;
        case ACT_LEVELS:  open_menu(SCR_LEVELS); break;
        case ACT_BADGES:  open_menu(SCR_BADGES); break;
        case ACT_HERO:    open_hero(SCR_PROFILE); break;
        case ACT_BACK:    if (fromHero) { open_hero(SCR_PROFILE); break; }        // else: the start menu
        // fall through
        case ACT_MENU:    open_menu(SCR_MENU); break;
        case ACT_SOUND:   S.sound = !S.sound; save_write(); break;
        case ACT_QUIT:    quit_game = true; break;
        case ACT_RESUME:  set_pause(false); break;
        case ACT_RESTART: start_level(G.level, true); break;
    }
    sfx(SFX_CLICK);
}
void update_menu(void) {
    if (touch_used()) show_touch = true;
    if (screen == SCR_STORY) { update_story(); return; }
    if (hero_screen()) { update_hero_menu(); return; }
    if (screen == SCR_LEVELS && focus < LEVEL_COUNT) world = focus;
    Item it[MAX_LEVELS + 2]; int n = build(it), over = -1;
    Vector2 m = virtual_mouse(), moved = GetMouseDelta(); bool click = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    for (int i = 0; i < n; i++) if (CheckCollisionPointRec(m, it[i].r)) over = i;
    if (over >= 0 && (click || moved.x || moved.y)) focus = over;

    bool left = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A), right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
    bool up = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W), down = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
    int fight = n - 2, before = focus;
    if (screen == SCR_LEVELS && down) focus = focus + 5 < fight ? focus + 5 : focus < fight ? fight : focus;          // the guardian and Back sit below the cards
    else if (screen == SCR_LEVELS && up) focus = focus >= fight ? world : focus >= 5 ? focus - 5 : focus;
    else if (right || down) focus = (focus + 1) % n;
    else if (left || up) focus = (focus + n - 1) % n;

    if (focus != before) sfx(SFX_CLICK);
    for (int i = 0; i < LEVEL_COUNT; i++) lift[i] += ((screen == SCR_LEVELS && world == i) - lift[i]) * fminf(1, GetFrameTime() * 14);

    if (screen == SCR_GAME && (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE))) activate(ACT_RESUME, 0);
    else if (screen == SCR_GAME && IsKeyPressed(KEY_R)) activate(ACT_RESTART, 0);
    else if ((screen == SCR_LEVELS || screen == SCR_BADGES) && IsKeyPressed(KEY_ESCAPE)) activate(ACT_BACK, 0);
    else if (click && over >= 0) activate(it[over].act, it[over].level);
    else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) activate(it[focus].act, it[focus].level);
}

// ---------- drawing ----------
void draw_box(Rectangle r, bool hot) {
    DrawRectangleRounded(r, .14f, 6, BOX);
    DrawRectangleRoundedLinesEx(r, .14f, 6, 2, hot ? GREEN_ : Fade(LINE, .6f));
}
void draw_lock(float x, float y) {
    DrawRectangleLinesEx((Rectangle){x - 7, y - 14, 14, 16}, 3, SOFT); DrawRectangleRec((Rectangle){x - 11, y - 3, 22, 16}, SOFT);
    DrawRectangleRec((Rectangle){x - 2, y + 2, 4, 6}, DARK);
}
static void draw_mini_map(const LevelDef *lv, float x, float y, float s) {      // tiny picture of the level
    for (int j = 0; j < lv->rows; j++) for (int i = 0; i < MAP_W; i++) {
        char c = lv->map[j][i]; int r = room_col(lv, i);
        unsigned col = c == '#' ? lv->wall[r] : c >= '1' && c <= '4' ? 0x4cff9a : c >= 'a' && c <= 'd' ? 0xd9534f : c == '*' || c == 'g' ? 0xf5c542 : c == '~' || c == '=' ? lv->pool[1] : c == '%' ? lv->wall[r] : lv->floor[r][(i + j) % 2];
        DrawRectangleRec((Rectangle){x + i * s, y + j * s, s, s}, HEX(col));
    }
}
static void draw_pips(float x, float y, int n) {              // difficulty: 1 to 5 small blocks, green to red
    static const unsigned c[] = {0x4cd08a, 0xa8d84c, 0xffd54a, 0xff9f43, 0xff5a5a};
    for (int i = 0; i < 5; i++) DrawRectangleRec((Rectangle){x + i * 9, y, 7, 7}, i < n ? HEX(c[n - 1]) : (Color){52, 58, 74, 255});
}
void draw_stars(float cx, float y, float r, int got, double age) {                 // three stars. age: they pop in one by one
    for (int i = 0; i < 3; i++) {
        float x = cx + (i - 1) * r * 2.5f, k = ease_back(progress(age - i * .25, .4f)); draw_star(x, y, r, (Color){58, 63, 80, 255});
        if (got >> i & 1 && k > 0) draw_star(x, y, r * k, GOLD_);
    }
}
static void draw_card(const Item *it, bool hot) {
    int n = it->level; const LevelDef *lv = &LEVELS[n]; bool locked = n >= S.unlocked; float up = lift[n]; double now = GetTime();
    Rectangle r = {it->r.x - 3 * up, it->r.y - 5 * up, it->r.width + 6 * up, it->r.height + 6 * up};
    if (n == refused && now - refusedAt < .4) r.x += sinf((now - refusedAt) * 50) * 5 * (1 - (now - refusedAt) / .4);       // no!
    int cx = r.x + r.width / 2; if (up > .02f) glow(cx, r.y + r.height / 2, 130, locked ? LINE : GREEN_, (.22f + .06f * sinf(now * 4)) * up);
    draw_box(r, hot);
    ui_text(TextFormat("World %d", n + 1), r.x + 10, r.y + 9, 13, locked ? DIM : SOFT); draw_pips(r.x + r.width - 53, r.y + 14, lv->difficulty);
    if (r.height > 150) {                      // room for the picture
        float s = 75.f / lv->rows > 6 ? 6 : 75.f / lv->rows, x = cx - MAP_W * s / 2, y = r.y + 30;
        draw_mini_map(lv, x, y, s);
        if (locked) { DrawRectangleRec((Rectangle){x, y, MAP_W * s, lv->rows * s}, Fade(BOX, .78f)); draw_lock(cx, y + 38); }
        center_bold(it->label, cx, r.y + 110, 14, locked ? DIM : WHITE);
        if (locked) { center_text("Locked", cx, r.y + 146, 13, DIM); return; }
        draw_stars(cx, r.y + 142, 10, S.stars[n], 99); if (n < FIGHTS && S.me.cores >> n & 1) draw_core(r.x + r.width - 17, r.y + 142, 8, n, now);
    }
    int per = completion(n); Rectangle bar = {r.x + 12, r.y + r.height - 32, r.width - 24, 6};
    DrawRectangleRounded(bar, 1, 4, (Color){52, 58, 74, 255}); if (per) DrawRectangleRounded((Rectangle){bar.x, bar.y, fmaxf(6, bar.width * per / 100), 6}, 1, 4, per == 100 ? GOLD_ : GREEN_);
    center_text(TextFormat("%d%% complete", per), cx, r.y + r.height - 21, 12, per == 100 ? GOLD_ : SOFT);
}
static const char *clock_text(int secs) { return TextFormat("%d:%02d", secs / 60, secs % 60); }
static void draw_world_info(int n) {           // the box under the cards: all about the chosen world
    static const char *hard[] = {"", "Easy", "Fair", "Tricky", "Hard", "Expert"};
    const LevelDef *lv = &LEVELS[n]; Rectangle r = {36, 280, 728, 98}; const char *d = TextFormat("Difficulty: %s", hard[lv->difficulty]);
    DrawRectangleRounded(r, .12f, 6, PANEL);
    ui_bold(lv->name, r.x + 16, r.y + 9, 17, WHITE); ui_text(d, r.x + r.width - 16 - ui_width(d, 13), r.y + 12, 13, SOFT);
    ui_text(lv->about, r.x + 16, r.y + 33, 14, (Color){236, 235, 230, 255});
    ui_text(TextFormat("You learn: %s", lv->sub), r.x + 16, r.y + 54, 13, SOFT);
    if (n < FIGHTS && n < S.unlocked) {
        bool won = S.me.cores >> n & 1; const char *g = won ? TextFormat("Guardian defeated in %s", clock_text(S.me.fights[n])) : guardian_open(n) ? "Its guardian waits for you!" : "Its guardian is still asleep"; ui_text(g, r.x + r.width - 16 - ui_width(g, 13), r.y + 54, 13, won || guardian_open(n) ? GOLD_ : DIM);
        if (focus >= LEVEL_COUNT) { ui_text(guardian_open(n) ? GUARDIANS[n].intro : guardian_need(n), r.x + 16, r.y + 74, 13, guardian_open(n) ? GREEN_ : GetTime() - refusedAt < .6 ? (Color){255, 138, 128, 255} : GOLD_); return; }
    }
    if (n >= S.unlocked) { ui_text(TextFormat("Locked. Finish world %d to open this one.", n), r.x + 16, r.y + 74, 13, GOLD_); return; }
    if (S.score[n]) ui_text(TextFormat("Best score %d     Best time %s     Fewest mistakes %d     Gems %d of %d", S.score[n], clock_text(S.best[n]), S.fewest[n], bits(S.gems[n]), GEMS), r.x + 16, r.y + 74, 13, GREEN_);
    else if (S.keys[n]) ui_text(TextFormat("In progress: %d of 4 keys, %d of %d gems", bits(S.keys[n]), bits(S.gems[n]), GEMS), r.x + 16, r.y + 74, 13, GREEN_);
    else ui_text(S.done[n] ? "Finished before scores were kept. Play it again to set a score and find the gems!" : TextFormat("Reward for finishing: %s", lv->reward), r.x + 16, r.y + 74, 13, GREEN_);
}
void draw_results(double t) {
    const Result *q = &G.result; double age = t - G.wonT0; float k = ease_out(progress(age - .5, .5f)); int mid = VIEW_W / 2; Rectangle r = {190, 66 + 30 * (1 - k), 420, 306};
    bool last = G.level == LEVEL_COUNT - 1;
    DrawRectangle(0, 0, VIEW_W, VIEW_H, Fade(DARK, .62f * k)); if (k <= 0) return;
    DrawRectangleRounded(r, .07f, 8, Fade(PANEL, k)); DrawRectangleRoundedLinesEx(r, .07f, 8, 2, Fade(GOLD_, k));
    center_letters(last ? "ALL WORLDS CLEARED!" : TextFormat("WORLD %d COMPLETE!", G.level + 1), mid, r.y + 16, 26, GOLD_, age - .7, 0);
    draw_stars(mid, r.y + 78, 22, q->stars, age - 1);
    const char *what[3] = {"Finish the world", "At most 2 mistakes", "Find all 3 gems"};
    for (int i = 0; i < 3; i++) center_text(what[i], mid + (i - 1) * 130, r.y + 110, 12, Fade(q->stars >> i & 1 ? GOLD_ : DIM, k));
    const char *name[4] = {"Time", "Mistakes", "Gems", "Score"}, *value[4] = {clock_text((int)q->time), TextFormat("%d", q->mistakes), TextFormat("%d of %d", q->gems, GEMS), TextFormat("%d%s", q->score, q->best ? "  new best!" : "")};
    for (int i = 0; i < 4; i++) { int y = r.y + 132 + i * 22; ui_text(name[i], 300, y, 15, Fade(SOFT, k)); ui_text(value[i], 420, y, 15, Fade(i == 3 && q->best ? GREEN_ : WHITE, k)); }
    const char *got = TextFormat("Earned in this run: %d XP and %d coins", G.gotXp, G.gotCoins); int gx = mid - ui_width(got, 14) / 2; draw_coin(gx - 12, r.y + 233, 6 * k); ui_text(got, gx, r.y + 225, 14, Fade((Color){255, 226, 140, 255}, k));
    if (q->reward) center_text(TextFormat("Reward: %s now flies with you!", LEVELS[G.level].reward), mid, r.y + 247, 14, Fade(GREEN_, k));
    const char *fight = last && !guardian_open(G.level) ? "[B] Guardians" : last ? "[B] Face the Null King" : "[B] Fight the guardian";
    center_text(last ? fight : TextFormat("[N] or tap: next world      %s", fight), mid, r.y + 266, 13, Fade(GOLD_, k)); center_text("[R] Play again with new questions      [Esc] Menu", mid, r.y + 284, 13, Fade(SOFT, k));
}
static void draw_heroes(double t) {            // your hero and a big bug beside the start menu
    int bob = (int)roundf(sinf(t * 2.2f) * 4), frame = (int)(t * 5) % 2; const int b = 13;
    glow(142, 256, 110, HEX(0xb99bff), .35f); glow(660, 262, 100, HEX(0xe5484d), .3f);
    Look me = my_look(); draw_hero_big(&me, (Pose){.t = t, .face = 1, .sinceAtk = 9}, 138, 316 + bob, 2.6f);
    const char *who = TextFormat("%s, level %d %s", S.me.name, hero_level(), HEROES[S.me.cls].name); center_text(who, 138, 340, 13, SOFT);
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) {
        char c = BUG_FRAME[frame][j][i];
        if (c != '.') DrawRectangle(608 + i * b, 210 - bob + j * b, b, b, c == 'g' ? HEX(0xe5484d) : c == 'w' ? WHITE : HEX(0x5a1216));
    }
}
void draw_menu(double t) {
    if (screen == SCR_STORY) { draw_story(t); return; }
    if (hero_screen()) { draw_hero_menu(t); return; }
    if (screen == SCR_LEVELS && focus < LEVEL_COUNT) world = focus;
    Item it[MAX_LEVELS + 2]; int n = build(it), mid = VIEW_W / 2;
    double age = t - openedAt; float k = ease_out(progress(age - .3, .6f));
    DrawRectangle(0, 0, VIEW_W, VIEW_H, Fade(DARK, screen == SCR_GAME ? .72f : .88f));
    if (screen == SCR_MENU) {
        int done = 0, stars = 0, sum = 0; for (int i = 0; i < LEVEL_COUNT; i++) { done += S.done[i]; stars += star_count(i); sum += completion(i); }
        center_letters("C QUEST", mid, 24, 64, GOLD_, age, 0);
        center_slide("Learn C, squash bugs, open the gates", mid, 98, 16, Fade(SOFT, k), 14 * (1 - k));
        draw_heroes(t);
        const char *sofar = TextFormat("%d of %d worlds,  %d of %d stars,  %d%% complete", done, LEVEL_COUNT, stars, LEVEL_COUNT * 3, sum / LEVEL_COUNT);
        center_text(sofar, mid, 386, 14, done == LEVEL_COUNT ? GOLD_ : SOFT);
        center_text("Arrow keys and Enter, or click", mid, 408, 12, DIM);
    } else if (screen == SCR_LEVELS) {
        center_letters("Choose a world", mid, 22, 30, WHITE, age, 0);
        draw_world_info(world);
    } else if (screen == SCR_BADGES) {
        center_letters("Achievements", mid, 22, 30, WHITE, age, 0);
        for (int i = 0; i < BADGE_COUNT; i++) {
            bool got = S.badges >> i & 1; Rectangle r = {60 + i % 2 * 346, 68 + i / 2 * 45, 334, 41};
            DrawRectangleRounded(r, .18f, 6, BOX); DrawRectangleRoundedLinesEx(r, .18f, 6, got ? 2 : 1, got ? GOLD_ : Fade(LINE, .5f));
            draw_star(r.x + 28, r.y + 21, 13, got ? GOLD_ : (Color){58, 63, 80, 255});
            ui_bold(BADGES[i].name, r.x + 54, r.y + 4, 14, got ? WHITE : DIM); ui_text(BADGES[i].how, r.x + 54, r.y + 22, 12, got ? SOFT : DIM);
        }
    } else {
        DrawRectangleRounded((Rectangle){260, 82, 280, 290}, .08f, 8, PANEL);
        center_letters("Paused", mid, 94, 24, WHITE, age, 0);
    }
    for (int i = 0; i < n; i++) {
        if (it[i].act == ACT_PICK) { draw_card(&it[i], i == focus); continue; }
        bool shut = it[i].act == ACT_FIGHT && !guardian_open(it[i].level); int size = it[i].act == ACT_FIGHT ? 14 : 16; draw_box(it[i].r, i == focus);
        center_text(it[i].label, it[i].r.x + it[i].r.width / 2 + (it[i].act == ACT_FIGHT ? 12 : 0), it[i].r.y + it[i].r.height / 2 - size / 2, size, shut ? DIM : WHITE);
        if (it[i].act == ACT_FIGHT) { if (shut) draw_lock(it[i].r.x + 22, it[i].r.y + 19); else draw_core(it[i].r.x + 22, it[i].r.y + 18, 9, it[i].level, t); }
    }
}
