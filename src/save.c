// Saved progress: a small text file next to the program (delete it to start over).
// The "current", "unlocked", "sound" and "level" lines are the same as in older versions; "asks", "world" and "total" came with the puzzle maps,
// "name", "hero", "wears", "items", "treasure" and "stats" with the characters, "learn", "trained", "forged" and "guardians" with the C skills. Unknown lines are skipped, missing ones are worked out
#include "game.h"
#include <stdio.h>
#include <string.h>

Save S;
static bool enabled;                           // off for the scripted demo and screenshots
static bool has_hero, has_learn;               // was there a "hero" line in the file? A "learn" line?

static const char *save_path(void) { return TextFormat("%scquest_save.txt", GetApplicationDirectory()); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void old_level(int n, int done, int keys, int set) {           // a "level" line. Alone (from an older version) it says enough to go on
    S.done[n] = done != 0; S.keys[n] = keys & 15; set = clampi(set, 1, QUESTION_SETS) - 1;
    if (done) S.stars[n] = 1;
    for (int i = 0; i < 4; i++) {
        S.steps[n][i] = keys >> i & 1;
        for (int k = 0; k < set + S.steps[n][i]; k++) S.known[n][i] |= 1 << (i + k) % 3;                  // rounds that were played before
    }
}
static void read_line(const char *s) {
    int v, n, a[12]; Player *p = &S.me;
    if (sscanf(s, "current %d", &v) == 1) S.level = v - 1;
    else if (sscanf(s, "unlocked %d", &v) == 1) S.unlocked = v;
    else if (sscanf(s, "sound %d", &v) == 1) S.sound = v != 0;
    else if (sscanf(s, "total bugs %d badges %d", a, a + 1) == 2) { S.kills = clampi(a[0], 0, 1000000); S.badges = a[1] & ((1 << BADGE_COUNT) - 1); }
    else if ((v = sscanf(s, "level %d done %d keys %d questions %d", &n, a, a + 1, a + 2)) >= 3) {
        if (n < 1 || n > MAX_LEVELS) return;
        if (v == 3) a[2] = a[0] && !(a[1] & 15) ? 2 : 1;              // saved before there were 3 questions per terminal
        old_level(n - 1, a[0], a[1], a[2]);
    } else if (sscanf(s, "asks %d %d %d %d %d steps %d %d %d %d known %d %d %d %d", &n, a, a + 1, a + 2, a + 3, a + 4, a + 5, a + 6, a + 7, a + 8, a + 9, a + 10, a + 11) == 13) {
        if (n < 1 || n > MAX_LEVELS) return;
        for (int i = 0; i < 4; i++) {
            int o[3] = {a[i] / 100 % 10, a[i] / 10 % 10, a[i] % 10};
            if (a[i] >= 0 && o[0] < 3 && o[1] < 3 && o[2] < 3 && o[0] != o[1] && o[1] != o[2] && o[0] != o[2]) memcpy(S.order[n - 1][i], o, sizeof o);
            S.steps[n - 1][i] = S.keys[n - 1] >> i & 1 ? clampi(a[4 + i], 1, 3) : 0; S.known[n - 1][i] = a[8 + i] & 7;
        }
    } else if (sscanf(s, "hero %d xp %d coins %d quick %d", a, a + 1, a + 2, a + 3) == 4) { has_hero = true; p->cls = a[0] - 1; p->xp = a[1]; p->coins = a[2]; p->quick = a[3]; }
    else if (!strncmp(s, "name ", 5)) { for (v = 0; s[5 + v] >= 32 && s[5 + v] < 127 && v < (int)sizeof p->name - 1; v++) p->name[v] = s[5 + v]; p->name[v] = 0; }
    else if (sscanf(s, "wears %d skin %d skins %d items %d %d %d %d %d", &n, a, a + 1, a + 2, a + 3, a + 4, a + 5, a + 6) == 8) {
        if (n >= 1 && n <= CLASSES) { p->skin[n - 1] = a[0]; p->skins[n - 1] = a[1]; memcpy(p->gear[n - 1], a + 2, sizeof p->gear[0]); }
    } else if (!strncmp(s, "items", 5)) {
        memset(p->have, 0, sizeof p->have);
        for (s += 5; sscanf(s, " %d:%d%n", a, a + 1, &n) == 2; s += n) if (a[0] > 0 && a[0] < MAX_ID) p->have[a[0]] = a[1];
    } else if (!strncmp(s, "forged", 6)) {
        for (s += 6; sscanf(s, " %d:%d%n", a, a + 1, &n) == 2; s += n) if (a[0] > 0 && a[0] < MAX_ID) p->plus[a[0]] = a[1];
    } else if (!strncmp(s, "trained", 7)) {
        s += 7; for (int i = 0; i < TOPIC_COUNT && sscanf(s, " %d%n", &v, &n) == 1; i++, s += n) p->trained[i] = clampi(v, 0, 99);
    } else if (sscanf(s, "learn floor %d tasks %d story %d", a, a + 1, a + 2) == 3) { has_learn = true; p->floor = a[0]; p->tasks = a[1]; p->story = a[2] & 255;
    } else if (sscanf(s, "guardians %d best %d %d %d %d %d", a, a + 1, a + 2, a + 3, a + 4, a + 5) == 6) {
        p->cores = a[0] & ((1 << FIGHTS) - 1); memcpy(p->fights, a + 1, sizeof p->fights);
    } else if (sscanf(s, "treasure %d chests %d passage %d", &n, a, a + 1) == 3) {
        if (n >= 1 && n <= MAX_LEVELS) { p->chests[n - 1] = a[0] & 255; p->secrets |= (a[1] & 1) << (n - 1); }
    } else if (sscanf(s, "stats seconds %d crits %d blocks %d bosses %d earned %d used %d", a, a + 1, a + 2, a + 3, a + 4, a + 5) == 6) {
        p->seconds = a[0]; p->crits = a[1]; p->blocks = a[2]; p->bosses = a[3]; p->earned = a[4]; p->used = a[5];
    } else if (sscanf(s, "world %d stars %d gems %d best %d score %d fewest %d time %d mistakes %d", &n, a, a + 1, a + 2, a + 3, a + 4, a + 5, a + 6) == 8) {
        if (n < 1 || n > MAX_LEVELS) return;
        n--; S.stars[n] = (a[0] & 7) | S.done[n]; S.gems[n] = a[1] & ((1 << GEMS) - 1);
        S.best[n] = clampi(a[2], 0, 359999); S.score[n] = clampi(a[3], 0, 99999); S.fewest[n] = clampi(a[4], -1, 9999); S.time[n] = clampi(a[5], 0, 359999); S.mistakes[n] = clampi(a[6], 0, 9999);
    }
}

void save_load(bool use_file) {
    enabled = use_file; has_hero = has_learn = false;
    S = (Save){.unlocked = 1, .sound = true};  // a brand new game
    for (int i = 0; i < MAX_LEVELS; i++) S.fewest[i] = -1;
    for (int i = 0; i < LEVEL_COUNT; i++) first_order(i);
    hero_new();
    bool found = false; char *text = enabled && FileExists(save_path()) ? LoadFileText(save_path()) : NULL;
    if (text) {
        for (char *line = strtok(text, "\r\n"); line; line = strtok(NULL, "\r\n")) read_line(line);
        UnloadFileText(text); found = true;
    }
    // the file may be damaged or edited by hand, so keep every value in range
    for (int i = 0; i < LEVEL_COUNT; i++) if (S.done[i] && S.unlocked < i + 2) S.unlocked = i + 2;
    S.unlocked = clampi(S.unlocked, 1, LEVEL_COUNT);
    S.level = clampi(S.level, 0, S.unlocked - 1);
    check_badges(false);
    if (found && !has_hero) hero_from_progress();
    else if (found && !has_learn) S.me.floor = level_at(S.me.xp);              // from before there was a level limit: nobody loses a level
    hero_check();
}

void save_write(void) {
    if (!enabled) return;
    char text[8192]; int n = snprintf(text, sizeof text, "C Quest save\ncurrent %d\nunlocked %d\nsound %d\n", S.level + 1, S.unlocked, S.sound);
    for (int i = 0; i < LEVEL_COUNT; i++) n += snprintf(text + n, sizeof text - n, "level %d done %d keys %d questions %d\n", i + 1, S.done[i], S.keys[i], S.order[i][0][0] + 1);
    for (int i = 0; i < LEVEL_COUNT; i++) {
        n += snprintf(text + n, sizeof text - n, "asks %d", i + 1);
        for (int k = 0; k < 4; k++) n += snprintf(text + n, sizeof text - n, " %d%d%d", S.order[i][k][0], S.order[i][k][1], S.order[i][k][2]);
        const int *a = S.steps[i], *b = S.known[i];
        n += snprintf(text + n, sizeof text - n, " steps %d %d %d %d known %d %d %d %d\n", a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3]);
        n += snprintf(text + n, sizeof text - n, "world %d stars %d gems %d best %d score %d fewest %d time %d mistakes %d\n", i + 1, S.stars[i], S.gems[i], S.best[i], S.score[i], S.fewest[i], S.time[i], S.mistakes[i]);
    }
    n += snprintf(text + n, sizeof text - n, "total bugs %d badges %d\n", S.kills, S.badges);
    const Player *p = &S.me; n += snprintf(text + n, sizeof text - n, "name %s\nhero %d xp %d coins %d quick %d\n", p->name, p->cls + 1, p->xp, p->coins, p->quick);
    for (int c = 0; c < CLASSES; c++) { const int *g = p->gear[c]; n += snprintf(text + n, sizeof text - n, "wears %d skin %d skins %d items %d %d %d %d %d\n", c + 1, p->skin[c], p->skins[c], g[0], g[1], g[2], g[3], g[4]); }
    n += snprintf(text + n, sizeof text - n, "items"); for (int id = 0; id < MAX_ID; id++) if (p->have[id]) n += snprintf(text + n, sizeof text - n, " %d:%d", id, p->have[id]);
    n += snprintf(text + n, sizeof text - n, "\n"); for (int i = 0; i < LEVEL_COUNT; i++) n += snprintf(text + n, sizeof text - n, "treasure %d chests %d passage %d\n", i + 1, p->chests[i], p->secrets >> i & 1);
    n += snprintf(text + n, sizeof text - n, "learn floor %d tasks %d story %d\ntrained", p->floor, p->tasks, p->story); for (int i = 0; i < TOPIC_COUNT; i++) n += snprintf(text + n, sizeof text - n, " %d", p->trained[i]);
    n += snprintf(text + n, sizeof text - n, "\nforged"); for (int id = 0; id < MAX_ID; id++) if (p->plus[id]) n += snprintf(text + n, sizeof text - n, " %d:%d", id, p->plus[id]);
    const int *f = p->fights; n += snprintf(text + n, sizeof text - n, "\nguardians %d best %d %d %d %d %d\n", p->cores, f[0], f[1], f[2], f[3], f[4]);
    snprintf(text + n, sizeof text - n, "stats seconds %d crits %d blocks %d bosses %d earned %d used %d\n", p->seconds, p->crits, p->blocks, p->bosses, p->earned, p->used);
    if (!SaveFileText(save_path(), text)) TraceLog(LOG_WARNING, "Could not save progress to %s", save_path());
}
