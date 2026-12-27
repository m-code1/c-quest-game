// The rules for the player's character: levels, coins, items, abilities. What each class and item is: data_heroes.c
#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// edit me: what the player earns ({experience, coins})
static const int NEW_CHALLENGE[2] = {40, 10}, OLD_CHALLENGE[2] = {12, 3}, NEW_WORLD[2] = {150, 60}, OLD_WORLD[2] = {50, 20},
    GEM[2] = {30, 15}, PASSAGE[2] = {20, 10}, CHEST[2] = {25, 25}, BADGE[2] = {50, 30}, BUG[2] = {3, 1}, FAST_BUG[2] = {4, 1}, GUARD[2] = {8, 3}, BIG_BUG[2] = {60, 40};
enum { FIRST_TRY = 10, STAR_COINS = 20, MAX_DEFENSE = 60, OLD_MAX_LEVEL = 20 };        // extra experience without a mistake, coins for a new star, most bites that can be blocked (percent)
int xp_for(int level) { level--; return 60 * level + 20 * level * (level - 1); }       // all the experience needed for a level
int level_at(int xp) { int l = 1; while (l < MAX_HERO_LEVEL && xp >= xp_for(l + 1)) l++; return l; }

const Gear *gear_by_id(int id) { for (int i = 0; id && i < GEAR_COUNT; i++) if (GEAR[i].id == id) return &GEAR[i]; return NULL; }
bool can_wear(int cls, const Gear *g) { return TYPES[g->type].classes >> cls & 1; }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

int hero_level(void) { int l = level_at(S.me.xp), cap = level_cap(); return l < cap ? l : cap; }

// ---------- strength ----------
Look my_look(void) { Look l = {S.me.cls, S.me.skin[S.me.cls]}; memcpy(l.gear, S.me.gear[S.me.cls], sizeof l.gear); return l; }
Stats stats_of(const Look *l) {
    const ClassDef *c = &HEROES[l->cls]; int level = hero_level(), haste = 0; const TypeDef *w = &TYPES[T_WAND]; Bonus know = c_bonus();
    Stats s = {c->hearts + (level >= 8) + (level >= 16) + (level >= 24), c->power + level - 1, c->defense, c->crit, c->speed};
    for (int i = -1; i < SLOTS; i++) {         // what you know about C first, then what you wear
        const Gear *g = i < 0 ? NULL : gear_by_id(l->gear[i]); if (!g && i >= 0) continue;
        const Bonus *b = g ? &g->gives : &know; if (i == WEAPON) { w = &TYPES[g->type]; s.power += FORGE_POWER[S.me.plus[g->id]]; }
        if (i == ARMOR) s.defense += FORGE_DEFENSE[S.me.plus[g->id]];
        haste += b->haste;
        s.hearts += b->hearts; s.power += b->power; s.defense += b->defense; s.crit += b->crit; s.speed += b->speed; s.range += b->range; s.cool += b->cool; s.xp += b->xp; s.coins += b->coins;
    }
    s.hearts = clampi(s.hearts, 1, 10); s.defense = clampi(s.defense, 0, MAX_DEFENSE); s.crit = clampi(s.crit, 0, 75);
    s.range += w->range; s.reload = w->reload * 100 / (100 + haste); s.step = .14f * 100 / s.speed; s.skill = c->cool * (100 - s.cool) / 100;
    return s;
}
Stats my_stats(void) { Look l = my_look(); return stats_of(&l); }
int max_hearts(void) { return my_stats().hearts; }

// ---------- news: short messages with a picture that slide in one after another ----------
static News queue[8]; static int waiting; static double shownAt = -1;
void news(const char *title, const char *text, int gear) {
    if (waiting == 8) return;
    News *n = &queue[waiting++]; snprintf(n->title, sizeof n->title, "%s", title); snprintf(n->text, sizeof n->text, "%s", text); n->gear = gear;
}
void news_hold(void) { shownAt = -1; }
void news_clear(void) { waiting = 0; shownAt = -1; }
const News *news_now(double t, float *age, float *length) {
    if (!waiting) return NULL;
    if (shownAt < 0 || shownAt > t) shownAt = t;
    *length = waiting > 1 ? 2.8f : 4.5f; *age = t - shownAt;
    if (*age <= *length) return &queue[0];
    memmove(queue, queue + 1, --waiting * sizeof *queue); shownAt = t; *age = 0; *length = waiting > 1 ? 2.8f : 4.5f;
    return waiting ? &queue[0] : NULL;
}

// ---------- getting and wearing things ----------
bool need_met(Need n) {
    switch (n.kind) {
        case NEED_NOTHING: return true;
        case NEED_LEVEL:   return hero_level() >= n.n;
        case NEED_WORLD:   return S.done[n.n - 1];
        case NEED_CHEST:   return S.me.chests[n.n / 10 - 1] >> (n.n % 10 - 1) & 1;
        case NEED_BOSS:    return S.me.bosses >= n.n;
        case NEED_BADGE:   return S.badges >> n.n & 1;
        case NEED_CORE:    return S.me.cores >> (n.n - 1) & 1;
    }
    return false;
}
const char *need_text(Need n) {
    switch (n.kind) {
        case NEED_LEVEL: return TextFormat("Reach level %d", n.n);
        case NEED_WORLD: return TextFormat("Finish world %d, %s", n.n, LEVELS[n.n - 1].name);
        case NEED_CHEST: return TextFormat("Hidden in a chest in world %d", n.n / 10);
        case NEED_BOSS:  return "Defeat the big bug in Sky Citadel";
        case NEED_BADGE: return TextFormat("Achievement: %s", BADGES[n.n].name);
        case NEED_CORE:  return TextFormat("Defeat the %s", GUARDIANS[n.n - 1].name);
        default:         return "";
    }
}
void give_unlocked(bool announce) {
    for (int i = 0; i < GEAR_COUNT; i++) {
        const Gear *g = &GEAR[i]; if (g->price || g->need.kind == NEED_NOTHING || S.me.have[g->id] || !need_met(g->need)) continue;
        S.me.have[g->id] = 1; if (announce && can_wear(S.me.cls, g)) news(TextFormat("New item: %s", g->name), "Put it on under My hero, Inventory", g->id);
    }
    for (int c = 0; c < CLASSES; c++) for (int k = 0; k < SKINS; k++) {
        const Skin *s = &HERO_SKINS[c][k]; if (s->price || S.me.skins[c] >> k & 1 || !need_met(s->need)) continue;
        S.me.skins[c] |= 1 << k; if (announce && c == S.me.cls) news(TextFormat("New skin: %s", s->name), "Put it on under My hero, Character", 0);
    }
}
static void fewer_hearts(void) { if (G.hearts > max_hearts()) G.hearts = max_hearts(); }       // after changing clothes
bool equip(int id) {
    const Gear *g = gear_by_id(id); if (!g || S.me.have[id] < 1) return false;
    Slot s = TYPES[g->type].slot; if (s == CONSUMABLE) { S.me.quick = id == HINT_SCROLL ? S.me.quick : id; return id != HINT_SCROLL; }
    if (!can_wear(S.me.cls, g)) return false;
    S.me.gear[S.me.cls][s] = id; fewer_hearts(); return true;
}
void take_off(Slot s) { if (s != WEAPON && s != ARMOR && s < SLOTS) { S.me.gear[S.me.cls][s] = 0; fewer_hearts(); } }
bool buy(int id) {
    const Gear *g = gear_by_id(id); if (!g || !g->price || !need_met(g->need) || S.me.coins < g->price) return false;
    if (S.me.have[id] >= (g->type == T_USE ? MAX_STACK : 1)) return false;
    S.me.coins -= g->price; S.me.have[id]++; return true;
}
bool buy_skin(int cls, int k) {
    const Skin *s = &HERO_SKINS[cls][k]; if (S.me.skins[cls] >> k & 1 || !s->price || !need_met(s->need) || S.me.coins < s->price) return false;
    S.me.coins -= s->price; S.me.skins[cls] |= 1 << k; return true;
}
void choose_hero(int cls, int skin) {
    if (!(S.me.skins[cls] >> skin & 1)) return;
    bool full = G.hearts >= max_hearts(); S.me.cls = cls; S.me.skin[cls] = skin; if (full) G.hearts = max_hearts();
    fewer_hearts();
}
bool use_quick(void) {
    int id = S.me.quick; const Gear *g = gear_by_id(id); if (!g || G.cur >= 0 || G.won || G.titleOn || G.paused) return false;
    if (!S.me.have[id]) { sfx(SFX_WRONG); say(TextFormat("No %s left. You can buy one under My hero, Inventory.", g->name)); return false; }
    if ((id == HEALTH_POTION || id == GRAND_POTION) && G.hearts >= max_hearts()) { say("Your hearts are full. Keep it for later."); return false; }
    if (id == HEALTH_POTION) { G.hearts++; say("One heart back. That was close!"); }
    if (id == GRAND_POTION) { G.hearts = max_hearts(); say("All your hearts are back!"); }
    if (id == STONE_SKIN) { if (G.stone) { say("Your skin is stone already."); return false; } G.stone = true; say("Your skin turns to stone. The next bite does nothing."); }
    if (id == FROST_FLASK) { G.frozen = G.clock + 6; G.flashC = HEX(0x9fe3ff); G.flashA = .4f; say("Everything freezes! The bugs stand still for 6 seconds."); }
    S.me.have[id]--; S.me.used++; sfx(id == FROST_FLASK ? SFX_ZAP : SFX_PICK); save_write(); return true;
}
bool spend_scroll(void) { if (!S.me.have[HINT_SCROLL]) return false; S.me.have[HINT_SCROLL]--; S.me.used++; return true; }

// ---------- earning experience and coins ----------
static int shown;                              // the level that was announced last
void gain(int xp, int coins) {
    Stats s = my_stats(); int before = shown;
    xp += (xp * s.xp + 50) / 100; coins += (coins * s.coins + 50) / 100;
    S.me.xp = clampi(S.me.xp + xp, 0, 999999); S.me.coins = clampi(S.me.coins + coins, 0, 999999); S.me.earned += coins; G.gotXp += xp; G.gotCoins += coins;
    if (G.lv) add_note(G.rx * TILE + 20, G.ry * TILE - 12, TextFormat("+%d XP", xp), HEX(0x9fe8ff));
    int now = shown = hero_level(); if (now <= before) { if (level_at(S.me.xp) > now && level_at(S.me.xp - xp) <= now) news("You are at your level limit", "Learn more C to go on: solve new challenges, or master a topic", -1); return; }
    G.hearts = max_hearts(); sfx(SFX_WIN);
    news(TextFormat("Level %d!", now), now == 8 || now == 16 || now == 24 ? "More power, one more heart, and all hearts are full" : "More power, and all your hearts are full", -1);
    for (int i = 0; i < GEAR_COUNT; i++) if (GEAR[i].need.kind == NEED_LEVEL && GEAR[i].need.n > before && GEAR[i].need.n <= now && can_wear(S.me.cls, &GEAR[i])) { news("New in the shop", TextFormat("%s for %d coins", GEAR[i].name, GEAR[i].price), GEAR[i].id); break; }
}
static void earn2(const int e[2]) { gain(e[0], e[1]); }
void hero_badge(void) { earn2(BADGE); }
void hero_event(int e) {
    int n = G.level; bool more = true;
    if (e == EV_SOLVED) { const int *r = G.fresh ? NEW_CHALLENGE : OLD_CHALLENGE; G.paidXp = G.gotXp; G.paidCoins = G.gotCoins; gain(r[0] + (G.tries ? 0 : FIRST_TRY), r[1]); G.paidXp = G.gotXp - G.paidXp; G.paidCoins = G.gotCoins - G.paidCoins; }
    else if (e == EV_KILL && G.victim) { const Bug *b = G.victim; if (b->boss) S.me.bosses++; earn2(b->boss ? BIG_BUG : b->guard ? GUARD : b->type == BUG_CRAWL ? BUG : FAST_BUG); more = b->boss; }
    else if (e == EV_GEM) earn2(GEM);
    else if (e == EV_SECRET) { if (S.me.secrets >> n & 1) return; S.me.secrets |= 1 << n; earn2(PASSAGE); }
    else if (e == EV_FINISH) gain((G.result.reward ? NEW_WORLD : OLD_WORLD)[0], (G.result.reward ? NEW_WORLD : OLD_WORLD)[1] + STAR_COINS * G.result.newstars);
    else more = false;
    if (more) give_unlocked(true);
}
void hero_chest(int n) {                       // the first time a chest is opened it holds a treasure too
    if (S.me.chests[G.level] >> n & 1) return;
    S.me.chests[G.level] |= 1 << n; if (S.me.have[HEALTH_POTION] < MAX_STACK) S.me.have[HEALTH_POTION]++;
    earn2(CHEST); give_unlocked(true); save_write();
}
void hero_clock(float dt) { static float part; part += dt; if (part >= 1) { S.me.seconds += (int)part; part -= (int)part; } }

// ---------- a new player, a save without a hero, a damaged save ----------
void hero_new(void) {
    S.me = (Player){.name = "Adventurer", .quick = HEALTH_POTION}; news_clear();
    for (int c = 0; c < CLASSES; c++) { S.me.skins[c] = 1; for (int s = 0; s < SLOTS; s++) { int id = HEROES[c].start[s]; S.me.gear[c][s] = id; if (id) S.me.have[id] = 1; } }
    S.me.have[HEALTH_POTION] = 2; S.me.have[HINT_SCROLL] = 1; shown = 1;
}
void hero_from_progress(void) {                // everything that was done before there were heroes counts too
    int xp = 0, coins = 0;
    for (int n = 0; n < LEVEL_COUNT; n++) {
        const LevelDef *lv = &LEVELS[n]; int solved = 0, gem = 0; for (int i = 0; i < 4; i++) solved += bits(S.known[n][i]);
        xp += solved * NEW_CHALLENGE[0] + bits(S.gems[n]) * GEM[0] + (S.done[n] ? NEW_WORLD[0] : 0);
        coins += solved * NEW_CHALLENGE[1] + bits(S.gems[n]) * GEM[1] + (S.done[n] ? NEW_WORLD[1] : 0) + bits(S.stars[n]) * STAR_COINS;
        for (int y = 0; y < lv->rows; y++) for (int x = 0; x < MAP_W; x++) gem += lv->map[y][x] == 'g';
        for (int k = 0; lv->chests[k]; k++) if (lv->chests[k] == 'g' && S.gems[n] >> gem++ & 1) { S.me.chests[n] |= 1 << k; xp += CHEST[0]; coins += CHEST[1]; }      // its gem was found, so it was opened
    }
    xp += S.kills * BUG[0] + bits(S.badges) * BADGE[0]; coins += S.kills * BUG[1] + bits(S.badges) * BADGE[1];
    S.me.xp = xp; S.me.coins = S.me.earned = coins; S.me.floor = level_at(xp);
}
void hero_check(void) {
    Player *p = &S.me; p->cls = clampi(p->cls, 0, CLASSES - 1); p->xp = clampi(p->xp, 0, 999999); p->coins = clampi(p->coins, 0, 999999);
    int *stat[] = {&p->seconds, &p->crits, &p->blocks, &p->bosses, &p->earned, &p->used}; for (int i = 0; i < 6; i++) *stat[i] = clampi(*stat[i], 0, 9999999);
    if (!p->name[0]) strcpy(p->name, "Adventurer");
    p->floor = clampi(p->floor, 0, OLD_MAX_LEVEL); p->tasks = clampi(p->tasks, 0, 999999); p->cores &= (1 << FIGHTS) - 1; for (int i = 0; i < TOPIC_COUNT; i++) p->trained[i] = clampi(p->trained[i], 0, 99);
    for (int i = 0; i < FIGHTS; i++) p->fights[i] = p->cores >> i & 1 ? clampi(p->fights[i], 0, 359999) : 0;
    for (int id = 0; id < MAX_ID; id++) { const Gear *g = gear_by_id(id); p->have[id] = g ? clampi(p->have[id], 0, g->type == T_USE ? MAX_STACK : 1) : 0; p->plus[id] = p->have[id] && g && forge_slot(g) >= 0 ? clampi(p->plus[id], 0, MAX_PLUS) : 0; }
    for (int c = 0; c < CLASSES; c++) {
        p->skins[c] = (p->skins[c] & ((1 << SKINS) - 1)) | 1; if (p->skin[c] < 0 || p->skin[c] >= SKINS || !(p->skins[c] >> p->skin[c] & 1)) p->skin[c] = 0;
        for (int s = 0; s < SLOTS; s++) {
            if (HEROES[c].start[s]) p->have[HEROES[c].start[s]] = 1;
            const Gear *g = gear_by_id(p->gear[c][s] > 0 && p->gear[c][s] < MAX_ID ? p->gear[c][s] : 0);
            if (!g || !p->have[g->id] || TYPES[g->type].slot != (Slot)s || !can_wear(c, g)) p->gear[c][s] = s == WEAPON || s == ARMOR ? HEROES[c].start[s] : 0;
        }
    }
    const Gear *q = gear_by_id(p->quick > 0 && p->quick < MAX_ID ? p->quick : 0); if (!q || q->type != T_USE || q->id == HINT_SCROLL) p->quick = HEALTH_POTION;
    give_unlocked(false); shown = hero_level();
}

// ---------- the ability of each class (Q key) ----------
float skill_left(void) { float all = my_stats().skill, gone = G.clock - G.skillAt; return G.skillAt < 0 || gone >= all ? 0 : 1 - gone / all; }
void skill(double t) {
    if (G.cur >= 0 || G.won || G.titleOn || G.paused || skill_left() > 0) return;
    Stats s = my_stats(); G.skillAt = G.clock; G.skillT0 = t; float cx = G.rx * TILE + 20, cy = G.ry * TILE + 22;
    switch (S.me.cls) {
        case WIZARD: {
            static const float D[8][2] = {{1,0},{.7071f,.7071f},{0,1},{-.7071f,.7071f},{-1,0},{-.7071f,-.7071f},{0,-1},{.7071f,-.7071f}};
            for (int i = 0; i < 8; i++) shoot(cx, cy, D[i][0], D[i][1], s.power, false, 0);
            G.lastAtk = t; sfx(SFX_ZAP); break; }
        case WARRIOR:
            sfx(SFX_ZAP); G.shake = 6;
            for (int i = 0; i < G.nbugs; i++) { Bug *b = &G.bugs[i]; if (hypotf(b->rx - G.rx, b->ry - G.ry) < (b->guardian ? 2.6f : 1.8f) && room_of(b->x, b->y) == room_of(G.px, G.py)) hit_bug(b, s.power * 3 / 2, false, t); }
            break;
        case ARCHER: shoot(cx, cy, G.aimx, G.aimy, s.power * 2, false, 99); G.lastAtk = t; sfx(SFX_SHOOT); break;
        case ASSASSIN: {
            sfx(SFX_SHOOT); if (G.inv < G.clock + .5) G.inv = G.clock + .5;
            for (int n = 0; n < 4; n++) {      // where it stands, then up to three steps over plain floor
                for (int i = 0; i < G.nbugs; i++) { Bug *b = &G.bugs[i]; if (hypotf(b->rx - G.px, b->ry - G.py) < (b->guardian ? 1.3f : .9f)) hit_bug(b, s.power * 2, true, t); }
                add_spark(G.px * TILE + 20, G.py * TILE + 20, 0, -.5f);
                if (n == 3 || !floor_tile(G.px + G.aimx, G.py + G.aimy)) break;
                try_move(G.aimx, G.aimy);
            }
            break; }
        case KNIGHT: G.wall = G.clock + 4; sfx(SFX_GATE); break;
    }
}
