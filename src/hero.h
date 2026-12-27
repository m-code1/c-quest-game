// The player's character: classes, skins, items, experience and coins. Included by game.h
#ifndef HERO_H
#define HERO_H
#include "raylib.h"
#include <stdbool.h>

// ---------- data (data_heroes.c) ----------
typedef enum { WIZARD, WARRIOR, ARCHER, ASSASSIN, KNIGHT, CLASSES } ClassId;
typedef enum { WEAPON, ARMOR, HELMET, SHIELD, ACCESSORY, SLOTS, CONSUMABLE = SLOTS } Slot;      // where an item is worn
typedef enum { COMMON, UNCOMMON, RARE, EPIC, LEGENDARY } Rarity;
typedef enum { T_WAND, T_SWORD, T_AXE, T_HEAVY, T_BOW, T_CROSSBOW, T_DAGGER, T_STARS,           // weapons
               T_CLOTH, T_LEATHER, T_MAIL, T_PLATE, T_HAT, T_HOOD, T_HELM, T_CROWN, T_SHIELD, T_CHARM, T_USE, ITEM_TYPES } ItemType;
typedef enum { SHOT_MAGIC, SHOT_SLASH, SHOT_ARROW, SHOT_STAB, SHOT_STAR } ShotKind;
typedef struct {                               // one kind of item: who can use it, and how it attacks
    const char *name; Slot slot; int classes;  // classes: 1 bit each
    ShotKind shot; float reload; int range, fly, reach, pierce;      // seconds between attacks; pixels it flies, pixels per frame, how close is a hit, bugs it goes through
} TypeDef;
typedef enum { NEED_NOTHING, NEED_LEVEL, NEED_WORLD, NEED_CHEST, NEED_BOSS, NEED_BADGE, NEED_CORE } NeedKind;
typedef struct { NeedKind kind; int n; } Need;                       // NEED_CHEST: world * 10 + number of the chest, both from 1
typedef struct { int hearts, power, defense, crit, speed, range, cool, xp, coins, haste; } Bonus;       // what an item, a C topic or a core adds (haste: percent more attacks)
typedef struct {
    int id;                                    // goes into the save file: never change or reuse one
    const char *name, *about; ItemType type; Rarity rarity; Bonus gives;
    Need need; int price;                      // price 0: you get it for free as soon as the need is met
    unsigned color[3]; int look;               // main, light, dark; look: ornament of a helmet, or picture of an accessory
} Gear;
typedef struct {
    const char *name, *tag, *about, *skill, *skillAbout; float cool;     // cool: seconds before the ability can be used again
    int hearts, power, defense, crit, speed;                             // at level 1. Speed 100 is the wizard's walk
    int start[SLOTS];                                                    // items it begins with (0 = none)
    int bob, stepMs;                                                     // walk animation: height and time of a step
} ClassDef;
#define SKINS 4                                // per class
typedef struct { const char *name; Need need; int price; unsigned c[9]; } Skin;      // colors: see hero_color in hero_art.c
extern const TypeDef TYPES[ITEM_TYPES];
extern const Gear GEAR[];
extern const int GEAR_COUNT;
extern const ClassDef HEROES[CLASSES];
extern const Skin HERO_SKINS[CLASSES][SKINS];
extern const char *RARITY_NAME[], *CATEGORY_NAME[];
enum { HEALTH_POTION = 70, GRAND_POTION, HINT_SCROLL, STONE_SKIN, FROST_FLASK };     // ids of the consumables
#define MAX_ID 100                             // ids are 1 to 99
#define GEAR_MAX 100                           // most items in data_heroes.c
#define MAX_HERO_LEVEL 25
#define TOPIC_COUNT 20                         // C topics, one per terminal (data_lessons.c)
#define FIGHTS 5                               // guardians (data_bosses.c)
#define MAX_PLUS 3                             // how often an item can be forged
#define MAX_STACK 9                            // of each consumable

// ---------- the player (saved) ----------
typedef struct {
    char name[14]; int cls, xp, coins;
    int skin[CLASSES], skins[CLASSES];         // worn skin; skins you own (1 bit each)
    int gear[CLASSES][SLOTS];                  // every class remembers what it wears
    int have[MAX_ID];                          // how many of each item, by id
    int quick;                                 // the consumable on the E key
    int chests[15], secrets;                   // treasures found: 1 bit per chest and per world
    int seconds, crits, blocks, bosses, earned, used;                    // statistics
    int trained[TOPIC_COUNT], tasks;           // practice tasks solved: for each topic, and all together
    int floor;                                 // the level limit never goes below this (the level from before there was a limit)
    int plus[MAX_ID];                          // forged items: +1, +2 or +3
    int cores, fights[FIGHTS], story;          // cores won back (1 bit each), best times in seconds, chapters seen (1 bit each)
} Player;

// ---------- rules (hero.c) ----------
typedef struct { int cls, skin, gear[SLOTS]; } Look;                     // a character to show or to measure, worn or only tried on
typedef struct { int hearts, power, defense, crit, speed, range, cool, xp, coins; float reload, step, skill; } Stats;
Look  my_look(void);
Stats stats_of(const Look *l);
Stats my_stats(void);
const Gear *gear_by_id(int id);
int   level_at(int xp);
int   hero_level(void);                        // the level from your experience, but never above what you know (level_cap)
int   xp_for(int level);                       // all the experience needed to reach a level
int   max_hearts(void);
bool  can_wear(int cls, const Gear *g);
bool  need_met(Need n);
const char *need_text(Need n);
bool  equip(int id);                           // these return false when it is not allowed
void  take_off(Slot s);
bool  buy(int id);
bool  buy_skin(int cls, int skin);
void  choose_hero(int cls, int skin);
bool  use_quick(void);                         // drink or throw the consumable on the E key
bool  spend_scroll(void);
void  gain(int xp, int coins);
void  hero_event(int event);                   // called by on_event
void  hero_badge(void);
void  hero_chest(int n);
void  give_unlocked(bool announce);            // items and skins that are free once their need is met
void  hero_new(void);
void  hero_from_progress(void);                // a save from before there were heroes: count what was already done
void  hero_check(void);                        // repair damaged values
void  hero_clock(float dt);
void  skill(double t);
float skill_left(void);                        // 1 just used, 0 ready
typedef struct { char title[64], text[96]; int gear; } News;            // gear: id of the item to picture, 0 a star, -1 an arrow up
void  news(const char *title, const char *text, int gear);
const News *news_now(double t, float *age, float *length);
void  news_hold(void);                         // show the current one again from the start, later
void  news_clear(void);

// ---------- drawing (hero_art.c, art in data_hero_art.c) ----------
typedef struct { double t; float x, y; int face, aimx, aimy; bool moving, won, picture; double sinceAtk; } Pose;     // picture: in a menu, not in the world
extern const char *HERO_FRONT[CLASSES][14], *HERO_BACK[CLASSES][14], *HERO_SIDE[CLASSES][14], *HERO_FEET[CLASSES][2][3];
extern const char *HELM_ART[3][8], *ORNAMENT[6][6], *SHIELD_ART[8], *ICON_ART[][10];
Color rarity_color(int r);
void  draw_hero(const Look *l, Pose p);
void  draw_hero_big(const Look *l, Pose p, float cx, float feet, float scale);   // for menus: middle and ground line
void  draw_portrait(const Look *l, float x, float y, float size, double t);      // head and shoulders in a square
void  draw_gear_icon(const Gear *g, float x, float y, float size, double t);
void  draw_coin(float x, float y, float r);
void  draw_skill_icon(int cls, float x, float y, float size, Color c);           // x, y: the middle
void  draw_staff(const Pose *p, double hx, double hy, const Gear *g);            // the wizard's wand (wizard.c)
#endif
