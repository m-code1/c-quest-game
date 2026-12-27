// The player's own screens: profile (dashboard), character (class and skin), inventory (items and shop),
// C skills (lessons and practice) and the forge.
// They open from the start menu and from the pause menu, and work with keys, mouse and touch
#include "game.h"
#include "minic.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef enum { DO_TAB, DO_BACK, DO_RENAME, DO_BADGES, DO_CLASS, DO_SKIN, DO_CHOOSE, DO_CATEGORY, DO_ITEM, DO_MAIN, DO_SECOND, DO_TOPIC, DO_PRACTICE, DO_FORGE } Do;
typedef struct { Rectangle r; Do act; int n; } Spot;                      // something that can be chosen
static Spot spots[48]; static int count, focus;
enum { TABS = 5, FIRST = TABS + 1 };           // the first spots are the tabs and Back; those of the screen begin at FIRST
static double openedAt, saidAt = -9; static const char *said = "";       // a short answer to the last button
static int cls, skin;                          // character screen: what is shown, not chosen yet
static int topic;                              // skills: the topic that is shown
static int category, item;                     // inventory: the open category, and the chosen item (its place in GEAR)
static bool naming; static char typed[14];     // changing the name?

static const Color DARK = {5, 6, 13, 255}, PANEL = {30, 34, 43, 255}, BOX = {20, 22, 28, 255}, LINE = {90, 98, 120, 255}, TEXT = {236, 235, 230, 255};
static const Color GREEN_ = {76, 208, 138, 255}, GOLD_ = {255, 213, 74, 255}, SOFT = {185, 180, 208, 255}, DIM = {120, 126, 150, 255}, RED_ = {255, 138, 128, 255}, BLUE_ = {110, 200, 255, 255};

bool hero_screen(void) { return screen >= SCR_PROFILE; }
bool typing_name(void) { return naming && screen == SCR_PROFILE; }
static void answer(const char *text) { static char keep[120]; snprintf(keep, sizeof keep, "%s", text); said = keep; saidAt = GetTime(); }
void hero_said(const char *text) { answer(text); }

// ---------- what belongs in which category ----------
static int category_of(const Gear *g) {
    Slot s = TYPES[g->type].slot; return g->type == T_WAND ? 1 : s == WEAPON ? 0 : s == ARMOR || s == HELMET ? 2 : s == SHIELD ? 3 : s == ACCESSORY ? 4 : 5;
}
static int list_items(int cat, int *out) {     // what your class can wear comes first
    int n = 0; for (int pass = 0; pass < 2; pass++) for (int i = 0; i < GEAR_COUNT; i++) if (category_of(&GEAR[i]) == cat && can_wear(S.me.cls, &GEAR[i]) != (pass == 1)) out[n++] = i;
    return n;
}
static bool worn(const Gear *g) { Slot s = TYPES[g->type].slot; return s == CONSUMABLE ? S.me.quick == g->id : S.me.gear[S.me.cls][s] == g->id; }
static void open_category(int cat) {           // choose what is worn, else the first item
    int list[GEAR_MAX], n = list_items(category = cat, list); item = list[0]; for (int i = n - 1; i >= 0; i--) if (worn(&GEAR[list[i]]) && can_wear(S.me.cls, &GEAR[list[i]])) item = list[i];
}

void open_hero(Screen s) {
    screen = s; openedAt = GetTime(); naming = false; said = ""; cls = S.me.cls; skin = S.me.skin[cls]; focus = s - SCR_PROFILE;
    if (s == SCR_ITEMS) open_category(S.me.cls == WIZARD ? 1 : 0);
    if (s == SCR_SKILLS && !topic_open(topic)) topic = 0;
}

// ---------- what can be chosen on each screen ----------
static void spot(float x, float y, float w, float h, Do act, int n) { if (count < 48) spots[count++] = (Spot){{x, y, w, h}, act, n}; }
static const Rectangle MAIN_BTN = {440, 386, 206, 36}, SECOND_BTN = {652, 386, 118, 36};
static const char *second_label(const Gear *g) {              // the small button next to the big one, or NULL
    if (!S.me.have[g->id] && g->type != T_USE) return NULL;
    Slot s = TYPES[g->type].slot; if (s == CONSUMABLE) return g->id == HINT_SCROLL ? NULL : worn(g) ? "On the E key" : "Set for E key";
    return worn(g) && s != WEAPON && s != ARMOR ? "Take off" : NULL;
}
static void build(void) {
    count = 0; for (int i = 0; i < TABS; i++) spot(20 + i * 97, 8, 92, 34, DO_TAB, SCR_PROFILE + i);
    spot(682, 8, 98, 34, DO_BACK, 0);
    if (screen == SCR_PROFILE) { spot(152, 126, 110, 32, DO_RENAME, 0); spot(618, 268, 162, 76, DO_BADGES, 0); }
    else if (screen == SCR_CLASS) {
        for (int i = 0; i < CLASSES; i++) spot(20, 52 + i * 76, 150, 70, DO_CLASS, i);
        for (int i = 0; i < SKINS; i++) spot(180 + i * 66, 316, 60, 62, DO_SKIN, i);
        spot(180, 386, 258, 40, DO_CHOOSE, 0);
    } else if (screen == SCR_SKILLS) {
        for (int i = 0; i < TOPIC_COUNT; i++) spot(20 + i % 4 * 104, 86 + i / 4 * 69, 100, 65, DO_TOPIC, i);
        spot(456, 384, 308, 36, DO_PRACTICE, 0);
    } else if (screen == SCR_FORGE) { for (int i = 0; i < 2; i++) spot(34 + i * 212, 380, 176, 36, DO_FORGE, i ? ARMOR : WEAPON); }
    else {
        int list[GEAR_MAX], n = list_items(category, list);
        for (int i = 0; i < 6; i++) spot(20 + i * 127.5f, 48, 122.5f, 32, DO_CATEGORY, i);
        for (int i = 0; i < n; i++) spot(20 + i % 5 * 81, 88 + i / 5 * 85, 76, 80, DO_ITEM, list[i]);
        spot(MAIN_BTN.x, MAIN_BTN.y, second_label(&GEAR[item]) ? MAIN_BTN.width : 330, MAIN_BTN.height, DO_MAIN, 0); if (second_label(&GEAR[item])) spot(SECOND_BTN.x, SECOND_BTN.y, SECOND_BTN.width, SECOND_BTN.height, DO_SECOND, 0);
    }
    if (focus >= count) focus = 0;
}
static int find(Do act, int n) { for (int i = 0; i < count; i++) if (spots[i].act == act && spots[i].n == n) return i; return 0; }
static int next_to(int from, int dx, int dy) {                // the closest thing in this direction
    Rectangle a = spots[from].r; float ax = a.x + a.width / 2, ay = a.y + a.height / 2, best = 1e9; int to = from;
    for (int i = 0; i < count; i++) {
        Rectangle b = spots[i].r; float x = b.x + b.width / 2 - ax, y = b.y + b.height / 2 - ay, on = dx ? x * dx : y * dy, off = dx ? fabsf(y) - (a.height + b.height) / 2 + 8 : fabsf(x) - (a.width + b.width) / 2 + 8;
        if (i == from || on < 8) continue;
        float cost = on + fmaxf(0, off) * 4 + (dx ? fabsf(y) : fabsf(x)) * .3f; if (cost < best) { best = cost; to = i; }
    }
    return to;
}

// ---------- the big buttons ----------
static const char *main_label(const Gear *g, bool *can) {     // inventory: what the big button does now
    bool use = g->type == T_USE; *can = true; int have = S.me.have[g->id];
    if ((!have || use) && g->price && need_met(g->need)) { *can = S.me.coins >= g->price && have < (use ? MAX_STACK : 1); return use && have >= MAX_STACK ? "Your bag is full" : TextFormat(use ? "Buy one: %d coins" : "Buy: %d coins", g->price); }
    if (!have) { *can = false; return "Locked"; }
    if (!can_wear(S.me.cls, g)) { *can = false; return "Not for this class"; }
    if (worn(g)) { *can = false; return "Equipped"; }
    return "Equip";
}
static const char *choose_label(bool *can) {                  // character: the same
    const Skin *s = &HERO_SKINS[cls][skin]; bool own = S.me.skins[cls] >> skin & 1; *can = true;
    if (own && cls == S.me.cls && skin == S.me.skin[cls]) { *can = false; return "This is you"; }
    if (own) return cls == S.me.cls ? "Wear this skin" : TextFormat("Play as %s", HEROES[cls].name);
    if (!need_met(s->need)) { *can = false; return "Skin locked"; }
    *can = S.me.coins >= s->price; return TextFormat("Buy skin: %d coins", s->price);
}
static void activate(Spot s) {
    bool can; const Gear *g = &GEAR[item];
    switch (s.act) {
        case DO_TAB: open_hero(s.n); break;
        case DO_BACK: leave_menu(); break;
        case DO_RENAME: naming = true; snprintf(typed, sizeof typed, "%s", S.me.name); while (GetCharPressed() > 0) {} break;
        case DO_BADGES: open_badges(); break;
        case DO_CLASS: cls = s.n; skin = S.me.skin[cls]; said = ""; break;
        case DO_SKIN: skin = s.n; said = ""; break;
        case DO_CHOOSE:
            choose_label(&can); if (!can) { sfx(SFX_WRONG); return; }
            if (!(S.me.skins[cls] >> skin & 1)) { buy_skin(cls, skin); answer("The skin is yours! Press again to wear it."); sfx(SFX_PICK); }
            else { choose_hero(cls, skin); answer(TextFormat("You are a %s now.", HEROES[cls].name)); sfx(SFX_CORRECT); }
            save_write(); return;
        case DO_CATEGORY: open_category(s.n); said = ""; break;
        case DO_ITEM: item = s.n; said = ""; break;
        case DO_MAIN:
            main_label(g, &can); if (!can) { sfx(SFX_WRONG); return; }
            if (g->price && (g->type == T_USE || !S.me.have[g->id])) { if (buy(g->id)) { answer(g->type == T_USE ? "One more in your bag." : can_wear(S.me.cls, g) ? "It is yours! Press again to put it on." : "It is yours! Another class can wear it."); sfx(SFX_PICK); } }
            else if (equip(g->id)) { answer("You put it on."); sfx(SFX_CORRECT); }
            save_write(); return;
        case DO_TOPIC: topic = s.n; said = ""; break;
        case DO_PRACTICE: if (!topic_open(topic)) { sfx(SFX_WRONG); return; } open_practice(topic); break;
        case DO_FORGE: if (forge_stop(s.n)) { answer(forge_stop(s.n)); sfx(SFX_WRONG); return; } said = ""; open_forge(s.n); break;
        case DO_SECOND: if (g->type == T_USE) equip(g->id); else take_off(TYPES[g->type].slot); answer(g->type == T_USE ? "Press E in a world to use it." : "You took it off."); save_write(); break;
    }
    sfx(SFX_CLICK);
}
static void update_name(void) {
    int ch, tapped = keyboard_key(), n = strlen(typed); bool save = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || tapped == '\r', stop = IsKeyPressed(KEY_ESCAPE);
    while ((ch = GetCharPressed()) > 0 || (tapped >= 32 && (ch = tapped))) { if (ch >= 32 && ch <= 126 && n < (int)sizeof typed - 1) { typed[n++] = ch; typed[n] = 0; } if (ch == tapped) tapped = 0; }
    if ((tapped == '\b' || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && n) typed[--n] = 0;
    if (!tapped && IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && virtual_mouse().y < (show_touch ? 284 : VIEW_H) && !CheckCollisionPointRec(virtual_mouse(), (Rectangle){146, 60, 124, 66})) save = true;       // a click next to it keeps the name
    if (save) { while (n && typed[n - 1] == ' ') typed[--n] = 0; const char *s = typed + strspn(typed, " "); if (*s) snprintf(S.me.name, sizeof S.me.name, "%s", s); save_write(); sfx(SFX_CORRECT); }
    if (save || stop) naming = false;
}
void update_hero_menu(void) {
    if (typing_name()) { update_name(); return; }
    if (G.cur >= 0) { update_quest(GetTime()); return; }       // a practice or forge task is open
    build(); int over = -1, before = focus; Vector2 m = virtual_mouse(), moved = GetMouseDelta(); bool click = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    for (int i = 0; i < count; i++) if (CheckCollisionPointRec(m, spots[i].r)) over = i;
    if (over >= 0 && (click || moved.x || moved.y)) focus = over;
    int dx = (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) - (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)), dy = (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) - (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W));
    if (dx || dy) { focus = next_to(focus, dx, dx ? 0 : dy); if (spots[focus].act == DO_ITEM) item = spots[focus].n; if (spots[focus].act == DO_TOPIC) topic = spots[focus].n; if (focus != before) sfx(SFX_CLICK); }       // keys: the chosen item follows
    bool enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    if (IsKeyPressed(KEY_ESCAPE)) { sfx(SFX_CLICK); leave_menu(); }
    else if (click && over >= 0) activate(spots[over]);
    else if (enter) {
        Do was = spots[focus].act; activate(spots[focus]); if (!hero_screen() || G.cur >= 0) return;
        build(); if (was == DO_ITEM) focus = find(DO_MAIN, 0); else if (was == DO_TOPIC) focus = find(DO_PRACTICE, 0); else if (was == DO_CLASS || was == DO_SKIN) focus = find(DO_CHOOSE, 0);      // Enter again confirms
    }
}

// ---------- drawing ----------
static void panel(float x, float y, float w, float h) { DrawRectangleRounded((Rectangle){x, y, w, h}, 14 / fminf(w, h), 6, PANEL); }
static void bar(float x, float y, float w, float h, float k, Color c) { DrawRectangleRec((Rectangle){x, y, w, h}, (Color){52, 58, 74, 255}); if (k > 0) DrawRectangleRec((Rectangle){x, y, w * fminf(1, k), h}, c); }
static void button(Rectangle r, const char *label, bool can, bool hot, Color c) {
    DrawRectangleRounded(r, .2f, 6, can ? Fade(c, .22f) : BOX); DrawRectangleRoundedLinesEx(r, .2f, 6, 2, hot ? WHITE : can ? c : Fade(LINE, .6f));
    center_text(label, r.x + r.width / 2, r.y + r.height / 2 - 8, 15, can ? WHITE : DIM);
}
static void right_text(const char *t, float x, float y, int size, Color c) { ui_text(t, x - ui_width(t, size), y, size, c); }
static const char *STAT_NAME[6] = {"Health", "Power", "Defense", "Critical", "Speed", "Range"};
static const float STAT_MAX[6] = {10, 90, 60, 75, 150, 560};
static int stat(const Stats *s, int i) { return i == 0 ? s->hearts : i == 1 ? s->power : i == 2 ? s->defense : i == 3 ? s->crit : i == 4 ? s->speed : s->range; }
static const char *stat_text(int i, int v) { return i == 0 ? TextFormat("%d hearts", v) : i == 2 || i == 3 ? TextFormat("%d%%", v) : i == 5 ? TextFormat("%.1f tiles", v / (float)TILE) : TextFormat("%d", v); }
static void draw_stats(const Stats *s, float x, float y, float w, float step) {
    static const unsigned c[6] = {0xff5a6e, 0xff9f43, 0x7fb4ff, 0xffd54a, 0x4cd08a, 0xc07aff}; float in = ease_out(progress(GetTime() - openedAt, .6f));
    for (int i = 0; i < 6; i++) {
        float Y = y + i * step; ui_text(STAT_NAME[i], x, Y, 13, SOFT); bar(x + 62, Y + 4, w - 136, 8, stat(s, i) / STAT_MAX[i] * in, HEX(c[i]));
        right_text(stat_text(i, stat(s, i)), x + w, Y, 13, TEXT);
    }
}
static void draw_tabs(void) {
    static const char *name[] = {"Profile", "Character", "Inventory", "C skills", "Forge"};
    for (int i = 0; i <= TABS; i++) {
        Rectangle r = spots[i].r; bool on = i < TABS && (int)screen == SCR_PROFILE + i; DrawRectangleRounded(r, .2f, 6, on ? PANEL : BOX); DrawRectangleRoundedLinesEx(r, .2f, 6, 2, focus == i ? GREEN_ : Fade(LINE, on ? .9f : .5f));
        center_text(i < TABS ? name[i] : "Back  [Esc]", r.x + r.width / 2, r.y + 9, 14, on || i == TABS ? WHITE : SOFT); if (on) DrawRectangleRec((Rectangle){r.x + 12, r.y + r.height - 5, r.width - 24, 3}, GREEN_);
    }
    const char *c = TextFormat("%d", S.me.coins); int w = ui_bold_width(c, 16); ui_bold(c, 666 - w, 16, 16, GOLD_); draw_coin(654 - w, 25, 8);
    c = TextFormat("Lv %d", hero_level()); right_text(c, 636 - w, 17, 14, BLUE_);
}
static void draw_avatar(const Look *l, float x, float y, float size, Color c, double t) {
    DrawRectangleRec((Rectangle){x, y, size, size}, (Color){44, 38, 70, 255}); glow(x + size / 2, y + size / 2, size / 2, HEX(0xb99bff), .35f);
    draw_portrait(l, x, y, size, t); DrawRectangleLinesEx((Rectangle){x - 3, y - 3, size + 6, size + 6}, 3, c); DrawRectangleLinesEx((Rectangle){x - 5, y - 5, size + 10, size + 10}, 2, Fade(DARK, .8f));
}
static const char *time_text(int s) { return s >= 3600 ? TextFormat("%d h %d min", s / 3600, s / 60 % 60) : s >= 60 ? TextFormat("%d min", s / 60) : TextFormat("%d s", s); }

static void draw_profile(double t) {
    Look me = my_look(); Stats s = my_stats(); const ClassDef *c = &HEROES[S.me.cls]; int level = hero_level(), from = xp_for(level), to = xp_for(level + 1); float in = ease_out(progress(t - openedAt, .7f));
    // who you are
    panel(20, 50, 256, 378); draw_avatar(&me, 38, 66, 92, rarity_color(level >= 20 ? 4 : level / 5), t);
    if (naming) { Rectangle r = {146, 62, 122, 28}; DrawRectangleRec(r, BOX); DrawRectangleLinesEx(r, 2, GREEN_); ui_bold(typed, 152, 68, 14, WHITE); if ((int)(t * 2) % 2) DrawRectangle(153 + ui_bold_width(typed, 14), 67, 2, 17, GREEN_); }
    else { int size = 18; while (size > 12 && ui_bold_width(S.me.name, size) > 122) size--; ui_bold(S.me.name, 146, 66, size, WHITE); }
    ui_text(TextFormat("Level %d %s", level, c->name), 146, 98, 14, BLUE_);
    Rectangle b = spots[FIRST].r; DrawRectangleRounded(b, .25f, 6, BOX); DrawRectangleRoundedLinesEx(b, .25f, 6, 2, focus == FIRST ? GREEN_ : Fade(LINE, .6f)); center_text(naming ? "Enter = save" : "Change name", b.x + b.width / 2, b.y + 8, 13, WHITE);
    bar(34, 176, 228, 12, (level == MAX_HERO_LEVEL ? 1 : fminf(1, (float)(S.me.xp - from) / (to - from))) * in, S.me.xp >= to && level < MAX_HERO_LEVEL ? GOLD_ : BLUE_); DrawRectangleLinesEx((Rectangle){34, 176, 228, 12}, 1, Fade(LINE, .8f));
    ui_text(TextFormat("%d XP", S.me.xp), 34, 192, 13, TEXT); right_text(level == MAX_HERO_LEVEL ? "Highest level!" : S.me.xp >= to ? TextFormat("Learn C for level %d", level + 1) : TextFormat("%d XP to level %d", to - S.me.xp, level + 1), 262, 192, 13, S.me.xp >= to && level < MAX_HERO_LEVEL ? GOLD_ : SOFT);
    draw_stats(&s, 34, 220, 228, 23);
    DrawRectangle(34, 362, 228, 1, Fade(LINE, .5f)); draw_skill_icon(S.me.cls, 48, 384, 20, GOLD_); ui_bold(c->skill, 68, 370, 14, GOLD_); ui_text(TextFormat("Q key, every %.0f seconds", s.skill), 68, 387, 12, SOFT);
    const Gear *q = gear_by_id(S.me.quick); if (q) ui_text(TextFormat("E key: %s (%d)", q->name, S.me.have[q->id]), 68, 404, 12, SOFT);
    // the worlds
    int solved = 0, stars = 0, gems = 0; panel(284, 50, 496, 208); ui_bold("World progress", 300, 60, 16, WHITE); int sum = 0; for (int i = 0; i < LEVEL_COUNT; i++) sum += completion(i);
    right_text(TextFormat("%d%% of the game", sum / LEVEL_COUNT), 764, 62, 13, SOFT);
    for (int i = 0; i < LEVEL_COUNT; i++) {
        float y = 88 + i * 33; bool locked = i >= S.unlocked; int per = completion(i); for (int k = 0; k < 4; k++) solved += bits(S.known[i][k]);
        stars += star_count(i); gems += bits(S.gems[i]); DrawRectangleRec((Rectangle){300, y, 26, 26}, Fade(HEX(LEVELS[i].floor[0][0]), locked ? .4f : 1)); center_bold(TextFormat("%d", i + 1), 313, y + 5, 14, locked ? DIM : WHITE);
        ui_text(LEVELS[i].name, 336, y + 5, 14, locked ? DIM : TEXT); if (locked) { ui_text("Locked", 480, y + 5, 13, DIM); continue; }
        draw_stars(496, y + 13, 8, S.stars[i], 99); bar(536, y + 8, 170, 10, per / 100.f * in, per == 100 ? GOLD_ : GREEN_); right_text(TextFormat("%d%%", per), 764, y + 5, 13, per == 100 ? GOLD_ : TEXT);
    }
    // numbers
    const char *name[6] = {"Challenges solved", "Stars", "Achievements", "Bugs defeated", "Gems found", "Time played"};
    for (int i = 0; i < 6; i++) {
        Rectangle r = {284 + i % 3 * 167, 268 + i / 3 * 84, 162, 76}; bool hot = i == 2 && focus == FIRST + 1; DrawRectangleRounded(r, .16f, 6, PANEL); if (i == 2) DrawRectangleRoundedLinesEx(r, .16f, 6, 2, hot ? GREEN_ : Fade(LINE, .6f));
        const char *v = i == 0 ? TextFormat("%d of %d", solved, LEVEL_COUNT * 12) : i == 1 ? TextFormat("%d of %d", stars, LEVEL_COUNT * 3) : i == 2 ? TextFormat("%d of %d", bits(S.badges), BADGE_COUNT) : i == 3 ? TextFormat("%d", S.kills) : i == 4 ? TextFormat("%d of %d", gems, LEVEL_COUNT * GEMS) : time_text(S.me.seconds);
        ui_bold(v, r.x + 14, r.y + 14, 20, i == 2 ? GOLD_ : WHITE); ui_text(name[i], r.x + 14, r.y + 44, 13, SOFT); if (i == 2) right_text("show", r.x + 150, r.y + 18, 12, hot ? GREEN_ : DIM);
    }
}

static Pose show_off(double t) {               // stands, walks, attacks and turns around
    double k = fmod(t, 9); Pose p = {.t = t, .face = 1, .sinceAtk = 9};
    if (k > 2.4 && k < 4.6) { p.aimx = 1; p.moving = true; } else if (k > 4.6 && k < 6.7) { p.aimx = 1; p.sinceAtk = fmod(k - 4.6, .7); }
    else if (k > 6.7 && k < 7.7) p.aimy = -1;
    return p;
}
static void draw_class_screen(double t) {
    const ClassDef *c = &HEROES[cls]; Look l = {cls, skin}; memcpy(l.gear, S.me.gear[cls], sizeof l.gear); Stats s = stats_of(&l); bool can;
    for (int i = 0; i < CLASSES; i++) {
        Rectangle r = spots[FIRST + i].r; Look k = {i, S.me.skin[i]}; memcpy(k.gear, S.me.gear[i], sizeof k.gear); bool on = i == cls;
        DrawRectangleRounded(r, .14f, 6, on ? PANEL : BOX); DrawRectangleRoundedLinesEx(r, .14f, 6, 2, focus == FIRST + i ? GREEN_ : on ? GOLD_ : Fade(LINE, .5f));
        draw_portrait(&k, r.x + 6, r.y + 8, 52, t); ui_bold(HEROES[i].name, r.x + 62, r.y + 16, 15, on ? WHITE : SOFT); ui_text(i == S.me.cls ? "Playing" : on ? "Preview" : "", r.x + 62, r.y + 38, 12, i == S.me.cls ? GREEN_ : GOLD_);
    }
    // preview
    panel(180, 52, 258, 256); glow(309, 220, 110, HEX(HERO_SKINS[cls][skin].c[5]), .16f); DrawEllipse(298, 282, 70, 10, Fade(BLACK, .4f)); clip_view((Rectangle){180, 52, 258, 256}); draw_hero_big(&l, show_off(t), 298, 282, 3.6f); EndScissorMode();
    ui_bold(HERO_SKINS[cls][skin].name, 192, 60, 14, GOLD_);
    for (int i = 0; i < SKINS; i++) {
        Rectangle r = spots[FIRST + 5 + i].r; Look k = {cls, i}; bool own = S.me.skins[cls] >> i & 1; k.gear[ARMOR] = HEROES[cls].start[ARMOR];
        DrawRectangleRounded(r, .16f, 6, i == skin ? PANEL : BOX); DrawRectangleRoundedLinesEx(r, .16f, 6, 2, focus == FIRST + 5 + i ? GREEN_ : i == skin ? GOLD_ : Fade(LINE, .5f)); draw_portrait(&k, r.x + 7, r.y + 6, 46, t);
        if (!own) { DrawRectangleRounded(r, .16f, 6, Fade(BOX, .55f)); if (need_met(HERO_SKINS[cls][i].need)) draw_coin(r.x + 48, r.y + 50, 7); else draw_lock(r.x + 46, r.y + 46); }
    }
    const char *label = choose_label(&can); button(spots[FIRST + 9].r, label, can, focus == FIRST + 9, GREEN_);
    // about this class
    panel(448, 52, 332, 374); ui_bold(c->name, 464, 62, 22, WHITE); ui_text(c->tag, 464, 90, 14, GOLD_); draw_wrapped(c->about, 464, 112, 300, 13, TEXT, 0, true);
    draw_stats(&s, 464, 154, 300, 22);
    DrawRectangle(464, 290, 300, 1, Fade(LINE, .5f)); draw_skill_icon(cls, 480, 314, 24, GOLD_); ui_bold(c->skill, 504, 299, 15, GOLD_); right_text(TextFormat("Q key, %.0f s", s.skill), 764, 301, 12, SOFT); draw_wrapped(c->skillAbout, 504, 320, 262, 13, TEXT, 0, true);
    char uses[160] = "Uses: "; for (int i = 0, first = 1; i < T_CROWN; i++) if (TYPES[i].classes >> cls & 1) { strcat(uses, first ? "" : ", "); strcat(uses, TYPES[i].name); first = 0; }
    if (TYPES[T_SHIELD].classes >> cls & 1) strcat(uses, ", Shield");
    draw_wrapped(uses, 464, 360, 300, 12, SOFT, 0, true);
    const Skin *k = &HERO_SKINS[cls][skin]; bool own = S.me.skins[cls] >> skin & 1; const char *line = t - saidAt < 4 && said[0] ? said : own ? "" : !need_met(k->need) ? TextFormat("Skin locked. %s", need_text(k->need)) : S.me.coins < k->price ? TextFormat("%d more coins for this skin", k->price - S.me.coins) : "";
    ui_text(line, 464, 402, 13, t - saidAt < 4 && said[0] ? GREEN_ : RED_);
}

static const char *short_need(Need n) { return n.kind == NEED_LEVEL ? TextFormat("Level %d", n.n) : n.kind == NEED_WORLD ? TextFormat("World %d", n.n) : n.kind == NEED_CHEST ? "Chest" : n.kind == NEED_BOSS ? "Big bug" : n.kind == NEED_CORE ? "Guardian" : "Medal"; }
static void draw_items(double t) {
    for (int i = 0; i < 6; i++) { Rectangle r = spots[FIRST + i].r; bool on = i == category; DrawRectangleRounded(r, .2f, 6, on ? PANEL : BOX); DrawRectangleRoundedLinesEx(r, .2f, 6, 2, focus == FIRST + i ? GREEN_ : on ? GOLD_ : Fade(LINE, .5f)); center_text(CATEGORY_NAME[i], r.x + r.width / 2, r.y + 8, 14, on ? WHITE : SOFT); }
    for (int i = FIRST + 6; i < count && spots[i].act == DO_ITEM; i++) {
        Rectangle r = spots[i].r; const Gear *g = &GEAR[spots[i].n]; bool have = S.me.have[g->id], fits = can_wear(S.me.cls, g), open = need_met(g->need), on = spots[i].n == item, use = g->type == T_USE; Color c = rarity_color(g->rarity);
        DrawRectangleRounded(r, .12f, 6, on ? PANEL : BOX); DrawRectangleGradientV(r.x + 4, r.y + 30, r.width - 8, r.height - 34, Fade(c, 0), Fade(c, .2f)); draw_gear_icon(g, r.x + 19, r.y + 11, 38, t);
        if (!have && !open) DrawRectangleRounded(r, .12f, 6, Fade(BOX, .62f)); else if (!fits) DrawRectangleRounded(r, .12f, 6, Fade(BOX, .45f));
        DrawRectangleRoundedLinesEx(r, .12f, 6, 2, focus == i ? GREEN_ : on ? WHITE : Fade(c, have ? .85f : .4f)); int cx = r.x + r.width / 2, y = r.y + 60;
        if (S.me.plus[g->id]) ui_bold(TextFormat("+%d", S.me.plus[g->id]), r.x + 52, r.y + 5, 13, GOLD_);
        if (have && worn(g) && fits) center_text(use ? TextFormat("%d, E key", S.me.have[g->id]) : "Equipped", cx, y, 12, GREEN_);
        else if (use && (have || open)) { center_text(TextFormat("%d in bag", S.me.have[g->id]), cx, y, 12, have ? TEXT : DIM); }
        else if (have) center_text("Owned", cx, y, 12, SOFT);
        else if (open) { const char *p = TextFormat("%d", g->price); int w = ui_width(p, 12); draw_coin(cx - w / 2 - 4, y + 8, 5); ui_text(p, cx - w / 2 + 5, y, 12, S.me.coins >= g->price ? GOLD_ : RED_); }
        else { draw_lock(r.x + r.width / 2, r.y + 32); center_text(short_need(g->need), cx, y, 12, DIM); }
    }
    // the chosen item, tried on
    const Gear *g = &GEAR[item]; bool fits = can_wear(S.me.cls, g), have = S.me.have[g->id], open = need_met(g->need), can; Slot slot = TYPES[g->type].slot; int who = S.me.cls; while (!can_wear(who, g)) who = (who + 1) % CLASSES;
    Look l = {who, S.me.skin[who]}; memcpy(l.gear, S.me.gear[who], sizeof l.gear); Stats now = stats_of(&l); if (slot < SLOTS) l.gear[slot] = g->id;
    Stats then = stats_of(&l); panel(430, 88, 350, 340); DrawRectangleRounded((Rectangle){440, 98, 116, 136}, .08f, 6, BOX); DrawEllipse(slot == CONSUMABLE ? 498 : 485, 224, 32, 5, Fade(BLACK, .5f));
    if (slot == CONSUMABLE) draw_gear_icon(g, 463, 130, 70, t); else { clip_view((Rectangle){440, 98, 116, 136}); draw_hero_big(&l, show_off(t), 485, 224, 1.8f); EndScissorMode(); }
    ui_bold(plus_name(g), 568, 98, 16, rarity_color(g->rarity)); ui_text(TextFormat("%s %s", RARITY_NAME[g->rarity], TYPES[g->type].name), 568, 120, 13, SOFT);
    char for_[64] = "For: "; if (TYPES[g->type].classes == 31) strcat(for_, "every class"); else for (int c = 0, first = 1; c < CLASSES; c++) if (can_wear(c, g)) { strcat(for_, first ? "" : ", "); strcat(for_, HEROES[c].name); first = 0; }
    ui_text(for_, 568, 138, 13, fits ? GREEN_ : RED_); draw_wrapped(g->about, 568, 160, 200, 13, TEXT, 0, true);
    if (slot == CONSUMABLE) { ui_text(TextFormat("In your bag: %d of %d", S.me.have[g->id], MAX_STACK), 446, 250, 14, TEXT); ui_text(g->id == HINT_SCROLL ? "It is used when you ask for a stronger hint." : "Use it with the E key, or tap its button.", 446, 272, 13, SOFT); }
    else for (int i = 0, n = 0; i < 8; i++) {                 // what changes: now > with this item
        int a = i < 6 ? stat(&now, i) : i == 6 ? (int)(10 / now.reload + .5f) : now.xp + now.coins + now.cool, b = i < 6 ? stat(&then, i) : i == 6 ? (int)(10 / then.reload + .5f) : then.xp + then.coins + then.cool; if (i == 7 && a == b) continue;
        float x = n % 2 ? 612 : 446, y = 246 + n / 2 * 22; n++; ui_text(i == 6 ? "Hits / s" : i == 7 ? (g->gives.xp ? "More XP" : g->gives.coins ? "More coins" : "Faster Q") : STAT_NAME[i], x, y, 13, SOFT);
        char from[24], to[24]; snprintf(from, 24, "%s", i == 5 ? TextFormat("%.1f", a / 40.f) : i == 6 ? TextFormat("%.1f", a / 10.f) : TextFormat(i == 2 || i == 3 || i == 7 ? "%d%%" : "%d", a)); snprintf(to, 24, "%s", i == 5 ? TextFormat("%.1f", b / 40.f) : i == 6 ? TextFormat("%.1f", b / 10.f) : TextFormat(i == 2 || i == 3 || i == 7 ? "%d%%" : "%d", b));
        if (a == b) ui_text(to, x + 74, y, 13, TEXT); else { ui_text(from, x + 74, y, 13, DIM); int w = x + 74 + ui_width(from, 13) + 5; DrawTriangle((Vector2){w, y + 4}, (Vector2){w, y + 12}, (Vector2){w + 6, y + 8}, SOFT); ui_bold(to, w + 11, y, 13, b > a ? GREEN_ : RED_); }
    }
    bool fresh = t - saidAt < 4 && said[0]; const char *line = fresh ? said : !have && !open ? need_text(g->need) : !have && S.me.coins < g->price ? TextFormat("%d more coins needed", g->price - S.me.coins) : have && !fits ? TextFormat("Your %s cannot use this", HEROES[S.me.cls].name) : "";
    ui_text(line, 446, 362, 13, fresh ? GREEN_ : !have && !open ? GOLD_ : RED_);
    const char *label = main_label(g, &can), *more = second_label(g); int mi = find(DO_MAIN, 0); button(spots[mi].r, label, can, focus == mi, GREEN_); if (more) button(spots[mi + 1].r, more, !(g->type == T_USE && worn(g)), focus == mi + 1, BLUE_);
}

// ---------- C skills ----------
static const char *RANK[] = {"Not learned yet", "Reader", "Writer", "Debugger", "Master"};
static const char *example_out(int n) {        // what the example prints: it really runs, once
    static char out[TOPIC_COUNT][60]; static bool ran[TOPIC_COUNT];
    if (!ran[n]) { ran[n] = true; RunResult r = run_c(TOPICS[n].example, TOPICS[n].input); snprintf(out[n], sizeof out[n], "%.59s", r.out); for (char *s = out[n]; *s; s++) if (*s == '\n') *s = '|'; }
    return out[n];
}
static void draw_pips(float x, float y, int rank) { for (int i = 0; i < 4; i++) DrawRectangleRec((Rectangle){x + i * 15, y, 12, 6}, i < rank ? rank == 4 ? GOLD_ : GREEN_ : (Color){52, 58, 74, 255}); }
static void draw_skills(double t) {
    panel(20, 50, 412, 30); int cap = level_cap(); ui_bold(TextFormat("C knowledge: %d of %d", ranks_total(), TOPIC_COUNT * 4), 32, 57, 14, GOLD_); right_text(cap == MAX_HERO_LEVEL ? "No level limit any more" : TextFormat("It lets you reach level %d", cap), 420, 58, 13, SOFT);
    for (int i = 0; i < TOPIC_COUNT; i++) {
        Rectangle r = spots[FIRST + i].r; int rank = topic_rank(i), size = 12; bool on = i == topic, open = topic_open(i); const LevelDef *lv = &LEVELS[i / 4];
        DrawRectangleRounded(r, .12f, 6, on ? PANEL : BOX); DrawRectangleRec((Rectangle){r.x + 2, r.y + 8, 4, r.height - 16}, HEX(lv->detail[0])); DrawRectangleRoundedLinesEx(r, .12f, 6, 2, focus == FIRST + i ? GREEN_ : on ? GOLD_ : Fade(LINE, .5f));
        while (size > 10 && ui_width(TOPICS[i].name, size) > 84) size--;
        ui_text(TOPICS[i].name, r.x + 11, r.y + 8, size, !open ? DIM : rank == 4 ? GOLD_ : WHITE); draw_pips(r.x + 11, r.y + 29, rank);
        if (!open) { draw_lock(r.x + 84, r.y + 44); ui_text("Locked", r.x + 11, r.y + 43, 11, DIM); } else ui_text(bonus_text(&TOPICS[i].per, rank ? rank : 1), r.x + 11, r.y + 43, 11, rank ? GREEN_ : DIM);
    }
    // the lesson
    const Topic *p = &TOPICS[topic]; int rank = topic_rank(topic); bool open = topic_open(topic); panel(440, 50, 340, 378); ui_bold(p->name, 456, 60, 18, WHITE); draw_pips(706, 67, rank);
    ui_text(TextFormat("World %d, terminal %d", topic / 4 + 1, topic % 4 + 1), 456, 84, 12, SOFT); right_text(RANK[rank], 764, 84, 12, rank == 4 ? GOLD_ : rank ? GREEN_ : DIM);
    int y = 104 + draw_wrapped(p->lesson, 456, 104, 308, 13, TEXT, 0, true) * 17 + 6, n = 1; for (const char *s = p->example; *s; s++) n += *s == '\n';
    DrawRectangleRounded((Rectangle){456, y, 308, n * 16 + 32}, .06f, 6, (Color){15, 18, 24, 255}); char code[300]; snprintf(code, sizeof code, "%s", p->example); int k = 0;
    for (char *s = strtok(code, "\n"); s; s = strtok(NULL, "\n")) ui_mono(s, 464, y + 6 + 16 * k++, 12, (Color){207, 232, 216, 255});
    DrawRectangle(464, y + n * 16 + 9, 292, 1, Fade(LINE, .5f)); ui_text("prints", 464, y + n * 16 + 13, 12, DIM); ui_mono(example_out(topic), 508, y + n * 16 + 13, 12, GOLD_);
    ui_text(TextFormat("Each rank: %s.  You have %s.", bonus_text(&p->per, 1), rank ? bonus_text(&p->per, rank) : "none yet"), 456, 340, 12, rank ? GREEN_ : SOFT);
    ui_text(rank_goal(topic), 456, 360, 12, rank == 4 ? GOLD_ : SOFT); button(spots[FIRST + TOPIC_COUNT].r, open ? S.me.trained[topic] ? TextFormat("Practice  (%d solved)", S.me.trained[topic]) : "Practice" : "Locked", open, focus == FIRST + TOPIC_COUNT, GREEN_); (void)t;
}

// ---------- the forge ----------
static void draw_forge(double t) {
    static const char *title[2] = {"Weapon", "Armor"}; static const char *work[] = {"one task", "two tasks", "three tasks"};
    for (int i = 0; i < 2; i++) {
        int slot = i ? ARMOR : WEAPON; const Gear *g = gear_by_id(S.me.gear[S.me.cls][slot]); float x = 20 + i * 212, mid = x + 102; panel(x, 50, 204, 378); if (!g) continue;
        int plus = S.me.plus[g->id]; const int *add = i ? FORGE_DEFENSE : FORGE_POWER; Color c = rarity_color(g->rarity); ui_text(title[i], x + 14, 60, 13, SOFT);
        DrawRectangleRounded((Rectangle){mid - 52, 82, 104, 104}, .08f, 6, BOX); glow(mid, 134, 40 + plus * 8, c, .2f + .1f * plus + .04f * sinf(t * 4)); draw_gear_icon(g, mid - 36, 98, 72, t);
        int size = 16; while (size > 11 && ui_bold_width(plus_name(g), size) > 180) size--; center_bold(plus_name(g), mid, 196, size, c);
        for (int k = 0; k < MAX_PLUS; k++) draw_star(mid - 26 + k * 26, 232, 10, k < plus ? GOLD_ : (Color){58, 63, 80, 255});
        const char *unit = i ? "% defense" : " power"; const char *stop = forge_stop(slot);
        center_text(plus ? TextFormat("Forged: +%d%s", add[plus], unit) : "Not forged yet", mid, 254, 13, plus ? GREEN_ : DIM);
        if (plus < MAX_PLUS) {
            center_bold(TextFormat("Next: +%d%s", add[plus + 1], unit), mid, 278, 14, WHITE); center_text(TextFormat("Solve %s in a row", work[plus]), mid, 302, 13, SOFT);
            const char *p = TextFormat("%d", forge_cost(g)); int w = ui_bold_width(p, 15); draw_coin(mid - w / 2 - 5, 334, 7); ui_bold(p, mid - w / 2 + 8, 325, 15, S.me.coins >= forge_cost(g) ? GOLD_ : RED_);
        } else center_text("It cannot get any better.", mid, 290, 13, GOLD_);
        if (stop && plus < MAX_PLUS) center_text(stop, mid, 354, 12, RED_);
        button(spots[FIRST + i].r, plus >= MAX_PLUS ? "Finished" : TextFormat("Forge to +%d", plus + 1), !stop, focus == FIRST + i, GREEN_);
    }
    panel(444, 50, 336, 378); ui_bold("Old Linker's forge", 460, 60, 17, WHITE); draw_wrapped("Metal only listens to working code. Solve the tasks and your weapon or armor gets stronger. They come from topics you have started, and you pay when the last one is right.", 460, 86, 304, 13, TEXT, 0, true);
    // the anvil
    for (int k = 0; k < 9; k++) { float a = fmodf(t * .8f + k * .37f, 1); DrawRectangle(604 + sinf(k * 2.3f) * 46 * a, 206 - a * 34, 3, 3, Fade(HEX(k % 2 ? 0xffd54a : 0xff8a3a), 1 - a)); }
    glow(604, 208, 60, HEX(0xff8a3a), .3f + .06f * sinf(t * 7)); DrawRectangle(560, 206, 96, 14, HEX(0x7c8398)); DrawRectangle(560, 206, 96, 4, HEX(0xb9c0d0)); DrawTriangle((Vector2){560, 206}, (Vector2){538, 210}, (Vector2){560, 220}, HEX(0x7c8398)); DrawRectangle(588, 220, 34, 14, HEX(0x5a6178)); DrawRectangle(574, 234, 62, 9, HEX(0x6a7082));
    // where the power comes from
    Look me = my_look(); Stats s = my_stats(); Bonus know = c_bonus(); const Gear *w = gear_by_id(me.gear[WEAPON]); int cores = 0, forged = w ? FORGE_POWER[S.me.plus[w->id]] : 0, base = HEROES[me.cls].power, lv = hero_level() - 1;
    for (int i = 0; i < FIGHTS; i++) if (S.me.cores >> i & 1) cores += GUARDIANS[i].bonus.power;
    int skills = know.power - cores, items = s.power - base - lv - know.power - forged; const char *name[] = {"Your class", "Level", "Items", "C skills", "Forge", "Cores"}; int val[] = {base, lv, items, skills, forged, cores};
    ui_bold(TextFormat("Your power: %d", s.power), 460, 256, 15, GOLD_); right_text("green: from knowing C", 764, 258, 11, SOFT);
    for (int i = 0; i < 6; i++) { float y = 280 + i * 18; ui_text(name[i], 460, y, 13, SOFT); bar(536, y + 4, 180, 8, (float)val[i] / (s.power ? s.power : 1), i > 2 ? GREEN_ : LINE); right_text(TextFormat("%d", val[i]), 764, y, 13, i > 2 ? GREEN_ : TEXT); }
    if (t - saidAt < 5 && said[0]) center_text(said, 612, 402, 13, GREEN_);
}

void draw_hero_menu(double t) {
    build(); DrawRectangle(0, 0, VIEW_W, VIEW_H, Fade(DARK, .93f)); draw_tabs();
    if (screen == SCR_PROFILE) draw_profile(t); else if (screen == SCR_CLASS) draw_class_screen(t); else if (screen == SCR_SKILLS) draw_skills(t); else if (screen == SCR_FORGE) draw_forge(t); else draw_items(t);
    draw_quest();                              // a practice or forge task
    if (typing_name() && show_touch) draw_keyboard();
}
