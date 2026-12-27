// C Quest (raylib) - shared types and function list
#ifndef GAME_H
#define GAME_H
#include "raylib.h"
#include "raymath.h"
#include "hero.h"
#include <stdbool.h>

#define TILE 40
#define MAP_W 20
#define MAP_MAX_H 16             // maps taller than the screen (11 rows) scroll up and down
#define VIEW_W 800            // virtual screen size (scaled to fit the window)
#define VIEW_H 440
#define MAX_BUGS 16
#define MAX_FOG 4
#define MAX_BOLTS 16
#define MAX_CRATES 4
#define GEMS 3                   // gems hidden in every world
#define MAX_SPARKS 64
#define MAX_NOTES 10              // numbers floating up over the map
#define DUST_COUNT 45
#define QUESTS_PER_LEVEL 4
#define QUESTION_SETS 3          // challenges per terminal: 0 read the code, 1 write the code, 2 find the bug
#define TOAST_SECS 4.2f          // how long a message at the bottom stays
#define MAX_LEVELS 15            // most levels the save file and level select can hold
#define HEX(h) ((Color){((h) >> 16) & 255, ((h) >> 8) & 255, (h) & 255, 255})

// ---------- level + quest data (data_levels.c, data_quests.c) ----------
typedef enum { BUG_CRAWL, BUG_FAST, BUG_CHASE, BUG_BLINK } BugType;
typedef struct { BugType type; int x, y; char axis; int lo, hi, speed, dir; int hp; bool guard; } BugDef;   // hp: how many times tougher than a normal bug (0 means 1, more is a big bug); guards open the guard door and never come back
typedef struct { int c, r, w, h, q; } FogDef;           // dark room (tiles), q = quest that lights it
typedef struct {
    const char *name, *sub, *intro;
    int cross, sx, sy;                                    // cross-map layout?, start tile
    unsigned floor[4][2], wall[4], detail[4], particle[4];
    int rows; const char *map[MAP_MAX_H];
    int nfog; FogDef fog[MAX_FOG];
    int nbugs; BugDef bugs[MAX_BUGS];
    // puzzles (objects.c). One letter per terminal, for example ".v.."
    const char *needs;                                    // what a terminal waits for: '.' nothing, 'v' the lever, 'o' the plates, 'e' the guards
    const char *powers;                                   // what its second challenge switches on: '.' nothing, '=' bridge, '|' beams, 'A' vault
    const char *chests;                                   // what is in each chest C, row by row: k key, g gem, h heart
    const char *signs[5];                                 // the text on each sign S, row by row
    const char *poolName; unsigned pool[2];               // the ~ tiles: name and two colors
    int difficulty; const char *about, *reward;           // world selection: 1 to 5, description, what finishing it gives
} LevelDef;
typedef enum { READ_CODE, WRITE_CODE, FIND_BUG } QuestKind;
typedef struct { const char *find, *with; } Test;          // run the program again with this text changed; find = NULL changes what the user types
typedef struct { const char *typed, *say; } Mistake;      // a wrong answer (or several, split by |) and what to tell the player
typedef struct {
    const char *title, *code, *prompt, *answer, *hint1, *hint2, *why;
    QuestKind kind;
    bool exact;                                           // compare like C does: words, capitals, symbols and ; count, spacing does not
    int line;                                             // FIND_BUG: the line with the mistake (1 is the first)
    const char *input;                                    // what the user types, for scanf
    Test tests[3];                                        // optional: a right answer must also work with these changes
    const char *also[8];                                  // optional: other correct answers
    Mistake wrong[6];                                     // optional: common mistakes
} Quest;
extern const LevelDef LEVELS[];
extern const int LEVEL_COUNT;
extern const Quest QUESTS[][QUESTS_PER_LEVEL][QUESTION_SETS];
typedef struct { const char *name, *lesson, *example; Bonus per; const char *input; } Topic;      // per: what each rank of this topic gives your hero
typedef struct {                                          // a practice task with $a, $b ... for random numbers (data_lessons.c)
    int topic; const char *title, *code, *prompt, *answer, *hint1, *hint2, *why; QuestKind kind; int line, lo[4], hi[4]; const char *input, *also[4]; Test tests[3];
} Task;
extern const Topic TOPICS[TOPIC_COUNT];
extern const Task TASKS[];
extern const int TASK_COUNT;
extern const char *WORDS[];
extern const int WORD_COUNT;
typedef struct {                                          // a boss (data_bosses.c)
    const char *name, *core, *gives, *intro; int hp, phases, xp, coins; Bonus bonus;      // hp: for each phase. gives, bonus: what its core does
    unsigned color[3]; float scale; int half, rows; const char *art[20];                  // art: the left half, the right half is its mirror
    const char *map[11];
} Guardian;
extern const Guardian GUARDIANS[FIGHTS];

// ---------- pixel art (data_sprites.c) ----------
extern const char *WIZ_FRONT[14], *WIZ_BACK[14], *WIZ_SIDE[14];      // the other classes: hero.h
extern const char *WIZ_FEET_FRONT[3], *WIZ_FEET_SIDE[3];
extern const char *BUG_FRAME[2][8];

// ---------- runtime state ----------
typedef struct { int x, y, hx, hy, lo, hi, dir; float rx, ry; BugType type; char axis;
                 double speed, next, rez; bool on, dead; int hp, maxhp; bool guard, boss; double hitAt; bool guardian; } Bug;
typedef struct { int x, y, hx, hy; float rx, ry; } Crate;                    // hx, hy: where it goes back to
typedef struct { float x, y, dx, dy, cx, cy, len; float tr[7][2]; int ntr; bool alive;
                 ShotKind kind; int power, range, pierce, hits; float fly, reach; bool crit; unsigned c1, c2; } Bolt;     // hits: bugs it went through (1 bit each)
typedef struct { float x, y, vx, vy, l; bool alive; } Spark;
typedef struct { float x, y, v, p; } Dust;
typedef struct { float x, y; char text[20]; Color c; double t0; } FloatText; // "+40 XP" or the damage of a hit

typedef struct { int x, y; double from, at, end; } Danger;                   // a floor tile that glows as a warning, and hurts from `at` to `end`
typedef struct { float x, y, vx, vy; bool alive; } Shot;                     // of a guardian
typedef struct {
    int phase, lamp, act, turn, round; bool shield, first; double t0, until, stun, blocked; float fx, fy, tx, ty, angle;      // lamp: the terminal with light
} Boss;
#define MAX_DANGERS 110
#define MAX_SHOTS 40
typedef enum { TASK_NONE, TASK_PRACTICE, TASK_FORGE, TASK_SHIELD } TaskFor;  // what is a generated question for? (NONE: a normal terminal)

typedef struct { int stars, newstars, mistakes, gems, score, reward; double time; bool best; } Result;     // how a finished run went

typedef struct {
    int level; const LevelDef *lv; int H; char map[MAP_MAX_H][MAP_W + 1];
    int px, py; float rx, ry; int face, aimx, aimy;       // tile, smooth position, facing, aim
    bool solved[4]; int hearts; bool won; double wonT0; Result result;       // solved: is the terminal's gate open?
    double clock;                                         // seconds of exploring: stops while paused, in a quest, and on the title card
    double inv, lastAtk;                                  // invulnerable until (clock), last shot time (game time)
    int cpx, cpy; float camy;                             // checkpoint; how far the view is scrolled
    int brass; bool lever; Crate crates[MAX_CRATES]; int ncrates, guards;    // puzzle state (opened doors change G.map)
    char doing; double doingT0;                           // the machine that was just switched on
    int badge;                                            // the last achievement in this run (1 = the first)
    double skillAt, skillT0, wall, frozen; bool stone;    // ability used at (clock, game time), shield wall and frost until (clock), stone skin on?
    bool fresh; const Bug *victim;                        // for hero_event: is this challenge new, which bug was defeated
    int gotXp, gotCoins, paidXp, paidCoins;               // earned in this run, and with the last answer
    FloatText notes[MAX_NOTES];
    Bug bugs[MAX_BUGS]; int nbugs; float fogA[MAX_FOG];
    Bolt bolts[MAX_BOLTS]; Spark sparks[MAX_SPARKS]; Dust dust[DUST_COUNT];
    float orbx, orby;                                     // wand tip (world pixels)
    float shake, flashA; Color flashC;
    bool titleOn; double titleT0;
    char toast[320]; double toastT0, toastIn, introAt; bool introPending;    // last shown, slid in at
    bool paused;
    // quest box
    TaskFor task; int topic, step, steps, slot; bool counted, more;               // a generated question: its topic; forging: which of how many, what is forged; does it count, go on with the next?
    bool arena; Boss boss; Danger danger[MAX_DANGERS]; Shot shots[MAX_SHOTS];     // a fight against a guardian (boss.c)
    int cur, tries, hint; const Quest *quest; char input[64]; int inlen;
    bool keys;                                            // on-screen keyboard showing?
    bool waitKeys;                                        // ignore typing until the keys held on opening are released
    char fb[320]; Color fbColor; double solveAt, fbT0;
} Game;
extern Game G;
extern RenderTexture2D bgTex;

// ---------- saved progress (save.c) ----------
typedef struct {
    int level, unlocked; bool sound;                      // level to continue, how many levels are open, sound on?
    bool done[MAX_LEVELS]; int keys[MAX_LEVELS];          // finished?, open gates in this run (1 bit each)
    int order[MAX_LEVELS][4][QUESTION_SETS];              // the order in which each terminal asks its challenges
    int steps[MAX_LEVELS][4], known[MAX_LEVELS][4];       // challenges solved in this run; ever solved (1 bit each)
    int stars[MAX_LEVELS], gems[MAX_LEVELS];              // 1 bit each: finished, few mistakes, all gems; gems found
    int best[MAX_LEVELS], score[MAX_LEVELS], fewest[MAX_LEVELS];             // best time (seconds, 0 = none), best score, fewest mistakes (-1 = none)
    int time[MAX_LEVELS], mistakes[MAX_LEVELS];           // the run that is going on now
    int kills, badges;                                    // bugs defeated, achievements (1 bit each)
    Player me;                                            // the character (hero.h)
} Save;
extern Save S;
void save_load(bool use_file);
void save_write(void);

// ---------- scores, stars and achievements (progress.c) ----------
typedef enum { EV_SOLVED, EV_MISTAKE, EV_KILL, EV_GEM, EV_SECRET, EV_FINISH } Event;
typedef struct { const char *name, *how; } Badge;
extern const Badge BADGES[];
extern const int BADGE_COUNT;
void on_event(Event e);                    // tell the scoring that something happened in the game
void check_badges(bool announce);
void first_order(int n);                   // the challenge order for the first time in world n
void new_run(int n);                       // forget the open gates of world n and pick challenges, new ones first
int  star_count(int n);
int  completion(int n);                    // 0 to 100 percent
int  bits(int v);                          // how many bits are 1
Color reward_color(void);                  // color of the companion chip

// ---------- knowing C makes you strong (learn.c) ----------
enum { TO_MASTER = 5 };                    // practice tasks to master a topic
extern const int FORGE_POWER[MAX_PLUS + 1], FORGE_DEFENSE[MAX_PLUS + 1];
int   topic_rank(int topic);               // 0 to 3: challenges solved at its terminal, 4: mastered with practice
bool  topic_open(int topic);               // is its world open?
int   ranks_total(void);                   // of all topics
int   solved_total(void);                  // different challenges ever solved, of 60
int   mastered_total(void);
int   level_cap(void);                     // the highest level your knowledge allows
Bonus c_bonus(void);                       // what all your topics and cores give together
const char *bonus_text(const Bonus *b, int times);
const char *rank_goal(int topic);          // how to get the next rank
const Quest *make_task(int topic, int kind, int place);    // place 0: training and forge, 1: the shield of a guardian
void  open_practice(int topic);
void  task_right(void);                    // the answer of a task is right: count it and pay
void  close_task(bool solved);
int   forge_slot(const Gear *g);           // WEAPON, ARMOR, or -1: cannot be forged
int   forge_cost(const Gear *g);
const char *forge_stop(int slot);          // why it cannot be forged now, or NULL
void  open_forge(int slot);
const char *plus_name(const Gear *g);      // "Iron sword +2"

// ---------- guardians (boss.c) ----------
bool  guardian_open(int n);
const char *guardian_need(int n);          // what to do before you may fight it
const LevelDef *arena_level(int n);
void  start_arena(int n);
void  boss_retry(void);                    // out of hearts: go on with the phase you were in
void  boss_terminal(int n);                // you walk into terminal n of the arena
void  boss_shield_down(void);
int   boss_damage(Bug *b, int power);      // what a hit really does: nothing with a shield, double while stunned
void  boss_was_hit(Bug *b);
void  update_boss(float dt);
void  draw_boss(const Bug *b, double t);
void  draw_dangers(double t);
void  draw_shots(double t);
void  draw_arena_terminal(float x, float y, int n, double t);
void  draw_boss_bar(double t);
void  draw_victory(double t);
void  draw_core(float x, float y, float r, int n, double t);
void  draw_guardian(int n, float cx, float feet, float scale, double t, Color tint);       // for pictures; tint: BLANK = its own colors
const char *boss_objective(void);

// ---------- story (story.c) ----------
typedef enum { TO_MENU, TO_WORLDS, TO_GAME } StoryEnd;
void  open_story(int chapter, StoryEnd then);              // one chapter, or with -1 all that you have seen
void  after_fight(void);                   // from the victory card to the next part of the story
void  update_story(void);
void  draw_story(double t);

// ---------- sound effects (sound.c) ----------
typedef enum { SFX_SHOOT, SFX_HIT, SFX_HURT, SFX_CORRECT, SFX_WRONG, SFX_GATE, SFX_WIN, SFX_CLICK, SFX_PICK, SFX_PUSH, SFX_ZAP, SFX_COUNT } Sfx;
void sounds_load(void);
void sounds_unload(void);
Wave sfx_wave(Sfx id);
void sfx(Sfx id);                          // play a sound (if sound is on)

// ---------- menus (menu.c) ----------
typedef enum { SCR_GAME, SCR_MENU, SCR_LEVELS, SCR_BADGES, SCR_STORY, SCR_PROFILE, SCR_CLASS, SCR_ITEMS, SCR_SKILLS, SCR_FORGE } Screen;     // from PROFILE on: hero_menu.c
extern Screen screen;
extern bool quit_game;
bool menu_open(void);                      // start menu, level select or pause menu showing?
void open_menu(Screen s);
void open_pause(void);
void update_menu(void);
void draw_menu(double t);
void draw_results(double t);                // the card after finishing a world
void leave_menu(void);                     // back to where this menu was opened: the start menu or the paused game
void open_badges(void);                    // the achievements, opened from the profile
void draw_box(Rectangle r, bool hot);
void draw_lock(float x, float y);
void draw_stars(float cx, float y, float r, int got, double age);
// the player's own screens (hero_menu.c): profile, character, inventory
bool hero_screen(void);
void open_hero(Screen s);
void hero_said(const char *text);          // a short message on the player's screens
void update_hero_menu(void);
void draw_hero_menu(double t);
bool typing_name(void);

// ---------- functions ----------
int   room_col(const LevelDef *lv, float x);   // which room a tile column belongs to
int   room_of(float x, float y);           // room number in the world being played: 0-3 for the main rooms, higher for the caves
bool  main_room(int room);
char  tile_at(int x, int y);               // map character, 0 if outside
void  load_level(int n);
void  start_level(int n, bool fresh);      // play a level and save; fresh = forget its solved quests
double game_time(void);                    // seconds, but the clock stops while the game is paused
void  set_pause(bool on);
void  say(const char *msg);
void  hurt(const char *msg);
void  try_move(int dx, int dy);
void  attack(double t);
void  shoot(float x, float y, float dx, float dy, int power, bool crit, int pierce);      // one shot of the weapon you hold
void  hit_bug(Bug *b, int power, bool crit, double t);
void  add_note(float x, float y, const char *text, Color c);
void  draw_notes(double t);
void  out_of_hearts(void);
// puzzle objects (objects.c)
void  objects_load(void);                  // find crates and gems in the map that was just loaded
bool  floor_tile(int x, int y);            // plain floor where a bug, a crate or a respawning wizard can stand
bool  use_object(int x, int y, int dx, int dy);            // the wizard walks into a tile: true if he may step on it
void  step_on(int x, int y);               // the wizard has arrived on a tile
bool  shot_stops(int x, int y);            // a wand shot reaches a tile (opens cracks, pulls levers, resets crates)
bool  terminal_on(int i);                  // does terminal i have power?
bool  powered(char device);                // is the bridge, beam or vault switched on?
void  update_objects(float dt);
void  draw_ground_objects(double t);       // below the wizard
void  draw_labels(double t);               // names of things close to the wizard
const char *objective(void);               // what to do next, in a few words
void  draw_gem(float x, float y, float s, Color c);
void  draw_star(float x, float y, float r, Color c);
// quests (quest.c)
typedef struct { bool right, slip; char say[320]; } Verdict;
Verdict judge(const Quest *q, const char *typed);          // is this answer right, and if not, why?
const Quest *quest_at(int i);              // the question terminal i asks now
void  open_quest(int i);
void  open_task(const Quest *q, TaskFor use, int topic);   // ask a generated question
void  close_quest(void);
void  submit_answer(double t);
Vector2 virtual_mouse(void);              // mouse position in the 800x440 virtual screen
void clip_view(Rectangle r);
bool  touch_used(void);                    // was the screen touched since the last call? (touch.c)
extern bool show_touch;                    // are the touch controls on?
int   keyboard_key(void);                  // on-screen keyboard: the letter that was tapped, or 0 (keyboard.c)
void  draw_keyboard(void);
void  update_quest(double t);              // typing, buttons, solve timer
void  draw_quest(void);
int   draw_wrapped(const char *text, int x, int y, int w, int size, Color c, float dy, bool show);        // wraps words, returns how many lines
void  update_bugs(double t, float dt);
void  draw_bug(const Bug *b, double t);
void  update_bolts(double t, float dt);
void  draw_bolts(double t);
void  add_spark(float x, float y, float vx, float vy);
void  update_sparks(float dt);
void  draw_sparks(void);
void  build_background(void);
void  draw_world(double t);                // tiles, torches, dust, fog
void  draw_player(double t, float X, float Y, bool moving);      // your hero in the world (wizard.c)
// fonts (font.c)
void fonts_load(void);
void fonts_unload(void);
void ui_view(float scale, float x, float y);                   // tell the text code how the camera maps to screen pixels
void ui_text(const char *t, int x, int y, int size, Color c);   // normal text
void ui_bold(const char *t, int x, int y, int size, Color c);   // titles
void ui_mono(const char *t, int x, int y, int size, Color c);   // code and typing
int  ui_width(const char *t, int size);
int  ui_bold_width(const char *t, int size);
int  ui_mono_width(const char *t, int size);
// moving text (font.c), timed in seconds like GSAP tweens
float progress(double age, float secs);    // 0 at the start, 1 when secs have passed
float ease_out(float k);                   // fast start, soft stop (GSAP power3.out)
float ease_in(float k);                    // soft start, fast end (GSAP power2.in)
float ease_back(float k);                  // goes a little too far, then settles (GSAP back.out)
void ui_slide(const char *t, int x, int y, int size, Color c, float dy);        // ui_text moved down by dy
void center_slide(const char *t, int cx, int y, int size, Color c, float dy);   // center_text moved down by dy
void center_letters(const char *t, int cx, int y, int size, Color c, double age, float dy);   // bold, letters pop in one by one
void center_text(const char *t, int cx, int y, int size, Color c);
void center_bold(const char *t, int cx, int y, int size, Color c);

void  glow(float x, float y, float r, Color c, float a);
void  shadow(float x, float y);
void  draw_wall(int x, int y);
#endif
