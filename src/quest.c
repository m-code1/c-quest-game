// Quests: checks and explains answers, and draws the quest box
#include "game.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "minic.h"

// ---------- comparing answers ----------
const Quest *quest_at(int i) {                 // terminals ask their three challenges one after another
    int step = S.steps[G.level][i]; return &QUESTS[G.level][i][S.order[G.level][i][step > 2 ? 2 : step]];
}

// Simple answers: spaces, capitals and a final ; do not matter
static void norm_text(const char *in, char *out) {
    int n = 0;
    for (; *in && n < 62; in++) if (!isspace((unsigned char)*in)) out[n++] = (char)tolower((unsigned char)*in);
    while (n > 0 && out[n - 1] == ';') n--;
    out[n] = 0;
}
// Would the code change its meaning if a and b were written without the space between them? (int x, or + +)
static bool needs_space(char a, char b) {
    if ((isalnum((unsigned char)a) || a == '_') && (isalnum((unsigned char)b) || b == '_')) return true;
    char pair[3] = {a, b, 0};
    return strstr("++ -- && || == <= >= != += -= *= /= %= -> << >>", pair) != NULL;
}
// Code: only spacing that C ignores is removed. The { after a loop and the } before while are optional
static void norm_code(const char *in, char *out) {
    int n = 0; char quote = 0; bool gap = false;
    while (*in == '}' || isspace((unsigned char)*in)) in++;
    for (; *in && n < 60; in++) {
        if (!quote && isspace((unsigned char)*in)) { gap = n > 0; continue; }
        if (gap && needs_space(out[n - 1], *in)) out[n++] = ' ';
        gap = false; out[n++] = *in;
        if (!quote) { if (*in == '"' || *in == '\'') quote = *in; }
        else if (*in == '\\' && in[1]) out[n++] = *++in;
        else if (*in == quote) quote = 0;
    }
    if (n > 0 && out[n - 1] == '{') n--;
    out[n] = 0;
}
static void norm(const char *in, char *out, bool exact) { if (exact) norm_code(in, out); else norm_text(in, out); }

static bool is_correct(const Quest *q, const char *typed) {
    char a[64], b[64]; norm(typed, a, q->exact); norm(q->answer, b, q->exact);
    if (!strcmp(a, b)) return true;
    for (int i = 0; i < 8 && q->also[i]; i++) { norm(q->also[i], b, q->exact); if (!strcmp(a, b)) return true; }
    return false;
}

// ---------- messages that teach ----------
static bool same_as_program(const Quest *q, const char *typed) {      // is it a line of the program, unchanged?
    char a[64], b[64], line[64]; norm_code(typed, a);
    for (const char *s = q->code; *s; s += strcspn(s, "\n"), s += *s == '\n') {
        snprintf(line, sizeof line, "%.*s", (int)strcspn(s, "\n"), s);
        char *note = strstr(line, "/*"); if (note) *note = 0;
        norm_code(line, b); if (b[0] && !strcmp(a, b)) return true;
    }
    return false;
}
static void no_spaces(const char *in, char *out, bool lower) {
    int n = 0; for (; *in && n < 62; in++) if (!isspace((unsigned char)*in)) out[n++] = lower ? (char)tolower((unsigned char)*in) : *in;
    out[n] = 0;
}
static bool same_letters(const Quest *q, const char *typed, bool any_case) {      // a right answer, if spaces are ignored?
    char a[64], b[64]; no_spaces(typed, a, any_case); no_spaces(q->answer, b, any_case);
    if (!strcmp(a, b)) return true;
    for (int i = 0; i < 8 && q->also[i]; i++) { no_spaces(q->also[i], b, any_case); if (!strcmp(a, b)) return true; }
    return false;
}
// A small slip in a right answer: say what it is (no heart lost). NULL if the answer is really wrong
static const char *slip(const Quest *q, const char *typed) {
    char t[80]; int n;
    if (!q->exact) {                                                  // "odd" instead of odd
        n = snprintf(t, sizeof t, "%s", typed + (typed[0] == '"')); if (n > 0 && t[n - 1] == '"') t[n - 1] = 0;
        return typed[0] == '"' && is_correct(q, t) ? "The quotes are not part of the answer." : NULL;
    }
    if (q->kind == FIND_BUG && same_as_program(q, typed)) return NULL;
    snprintf(t, sizeof t, "%s;", typed); if (is_correct(q, t)) return "It still needs a ; at the end.";
    n = snprintf(t, sizeof t, "%s", typed); while (n > 0 && (t[n - 1] == ';' || t[n - 1] == ' ')) t[--n] = 0;
    if (is_correct(q, t)) return "It does not need a ; at the end.";
    if (same_letters(q, typed, false)) return "Check the spaces.";
    if (same_letters(q, typed, true)) return "Check the capitals: C treats A and a as different letters.";
    return NULL;
}
// What to say about a wrong answer, or NULL if there is nothing special to say
static const char *teach(const Quest *q, const char *typed) {
    char a[64], b[64], one[64]; norm(typed, a, q->exact); int n = (int)strlen(a); while (n > 0 && a[n - 1] == ';') a[--n] = 0;
    for (int i = 0; i < 6 && q->wrong[i].typed; i++)
        for (const char *s = q->wrong[i].typed; *s; s += strcspn(s, "|"), s += *s == '|') {
            snprintf(one, sizeof one, "%.*s", (int)strcspn(s, "|"), s);
            norm(one, b, q->exact); n = (int)strlen(b); while (n > 0 && b[n - 1] == ';') b[--n] = 0;
            if (b[0] && !strcmp(a, b)) return q->wrong[i].say;
        }
    if (q->kind == FIND_BUG && same_as_program(q, typed)) return "That line is still the same as in the program. Find the part to change.";
    bool number = true, letters = false;
    for (const char *s = q->answer; *s; s++) if (!isdigit((unsigned char)*s)) number = false;
    for (const char *s = typed; *s; s++) if (isalpha((unsigned char)*s)) letters = true;
    if (!q->exact && number && letters) return "The program prints a number, so type only digits.";
    return NULL;
}

// ---------- running the player's code ----------
// Puts the typed code in its place in the program: the blank, or the line with the bug
static void build_program(const Quest *q, const char *typed, const Test *t, char *out, int size) {
    char code[600]; const char *cut = t && t->find ? strstr(q->code, t->find) : NULL;      // first the change this test makes
    if (cut) snprintf(code, sizeof code, "%.*s%s%s", (int)(cut - q->code), q->code, t->with, cut + strlen(t->find));
    else snprintf(code, sizeof code, "%s", q->code);
    const char *from, *to;
    if (q->kind == WRITE_CODE) { from = strstr(code, "___"); if (!from) from = code; to = from + strspn(from, "_"); }
    else {
        from = code; for (int i = 1; i < q->line; i++) from = strchr(from, '\n') + 1;
        to = from + strcspn(from, "\n");
    }
    char was[80], now[80]; norm_code(typed, now); const char *open = "", *close = "";
    if (q->kind == FIND_BUG) {                                        // the } before and the { after are optional, also when typing
        snprintf(was, sizeof was, "%.*s", (int)(to - from), from); size_t n = strlen(was); while (n && was[n - 1] == ' ') n--;
        const char *first = was + strspn(was, " "); size_t m = strlen(typed); while (m && typed[m - 1] == ' ') m--;
        if (*first == '}' && typed[strspn(typed, " ")] != '}') open = "} ";
        if (n && was[n - 1] == '{' && m && typed[m - 1] != '{') close = " {";
    }
    snprintf(out, size, "%.*s%s%s%s%s", (int)(from - code), code, open, typed, close, to);
}
static void one_line(const char *in, char *out, int size) {           // what is printed, with every run of spaces and new lines as one space
    int n = 0; for (; *in && n < size - 1; in++) if (!isspace((unsigned char)*in)) out[n++] = *in; else if (n && out[n - 1] != ' ') out[n++] = ' ';
    while (n && out[n - 1] == ' ') n--;
    out[n] = 0;
}
static bool prints(const char *code) { return strstr(code, "printf") || strstr(code, "puts") || strstr(code, "putchar"); }

// Does the finished program do the same as with the model answer, also with other values? If not, say explains what happens
static bool works(const Quest *q, const char *typed, char *say, int size) {
    char prog[800], want[160], got[160];
    if (prints(typed) && !prints(q->answer)) { snprintf(say, size, "Another line does the printing already. Your line only has to do its own job."); return false; }
    for (int k = -1; k < 3 && (k < 0 || q->tests[k].with); k++) {
        const Test *t = k < 0 ? NULL : &q->tests[k]; const char *input = t && !t->find ? t->with : q->input;
        build_program(q, q->answer, t, prog, sizeof prog); RunResult good = run_c(prog, input);
        build_program(q, typed, t, prog, sizeof prog); RunResult r = run_c(prog, input);
        one_line(good.out, want, sizeof want); one_line(r.out, got, sizeof got);
        if (r.status == RUN_BAD_CODE) { snprintf(say, size, "This does not compile. Line %d: %s", r.line, r.msg); return false; }
        char when[80] = ""; if (t) { snprintf(when, sizeof when, t->find ? " with %s" : " when the user types %s", t->with); size_t n = strlen(when); if (when[n - 1] == ';') when[n - 1] = 0; }
        if (r.status == RUN_CRASH) { snprintf(say, size, "It compiles, but line %d goes wrong%s. %s", r.line, when, r.msg); return false; }
        if (r.status == RUN_ENDLESS) { snprintf(say, size, "It compiles, but it goes wrong%s. %s", when, r.msg); return false; }
        if (strcmp(want, got)) {
            if (t) snprintf(say, size, "It works for this value, but%s it prints %s instead of \"%s\".", when, got[0] ? TextFormat("\"%.50s\"", got) : "nothing", want);
            else snprintf(say, size, "It runs, but it prints %s and it should print \"%s\".", got[0] ? TextFormat("\"%.50s\"", got) : "nothing", want);
            return false;
        }
        if (r.leaks > good.leaks) { snprintf(say, size, "It prints the right thing, but the memory from malloc is never given back."); return false; }
    }
    return true;
}
// In a "find the bug" question: is this a changed copy of a line that was fine? Gives its number, or 0
static int other_line(const Quest *q, const char *typed) {
    char a[64], b[64], line[80]; norm_code(typed, a); int la = (int)strlen(a), best = 0, n = 0; float most = .6f;
    for (const char *s = q->code; *s; s += strcspn(s, "\n"), s += *s == '\n') {
        n++; snprintf(line, sizeof line, "%.*s", (int)strcspn(s, "\n"), s); norm_code(line, b); int lb = (int)strlen(b), row[64] = {0};
        for (int i = 0; i < la; i++) for (int j = 0, corner = 0; j < lb; j++) {       // longest run of letters they share, in order
            int up = row[j + 1]; row[j + 1] = a[i] == b[j] ? corner + 1 : up > row[j] ? up : row[j]; corner = up;
        }
        float alike = la + lb ? 2.f * row[lb] / (la + lb) : 0;
        if (alike > most || (alike == most && n == q->line)) { most = alike; best = n; }
    }
    return best == q->line ? 0 : best;
}

Verdict judge(const Quest *q, const char *typed) {
    Verdict v = {0}; char said[300] = ""; const char *lesson = NULL, *almost; int other = 0;
    if (is_correct(q, typed)) { v.right = true; return v; }
    lesson = teach(q, typed);
    if (!lesson && q->kind == FIND_BUG) other = other_line(q, typed);
    if (!lesson && !other && q->kind != READ_CODE && works(q, typed, said, sizeof said)) { v.right = true; snprintf(v.say, sizeof v.say, "Your own version works too."); return v; }
    if (lesson && q->kind != READ_CODE && works(q, typed, said, sizeof said)) { v.slip = true; snprintf(v.say, sizeof v.say, "It works, but: %s (no heart lost)", lesson); return v; }
    almost = slip(q, typed);
    if (almost) { v.slip = true; snprintf(v.say, sizeof v.say, "Almost! %s (no heart lost)", almost); }
    else if (lesson) snprintf(v.say, sizeof v.say, "%s", lesson);
    else if (other) snprintf(v.say, sizeof v.say, "Line %d was fine as it was. The mistake is in another line.", other);
    else snprintf(v.say, sizeof v.say, "%s", said);                   // empty for "read the code": then a hint is shown
    return v;
}

// ---------- the quest box ----------
static double box_time(void) { return hero_screen() ? GetTime() : game_time(); }          // the game clock stands still behind the hero screens
static void set_fb(const char *s, Color c) { snprintf(G.fb, sizeof G.fb, "%s", s); G.fbColor = c; G.fbT0 = box_time(); }
static bool for_free(void) { return G.task == TASK_PRACTICE || G.task == TASK_FORGE; }                // no hearts at stake
static const Color RED_ = {255, 138, 128, 255}, GREEN_ = {76, 208, 138, 255}, WHITE_ = {236, 235, 230, 255}, GOLD_ = {255, 213, 74, 255};

static void open_box(int i, const Quest *q, TaskFor use) {
    G.cur = i; G.quest = q; G.task = use; G.tries = 0; G.hint = 0; G.inlen = 0; G.input[0] = 0; G.fb[0] = 0; G.solveAt = 0;
    G.waitKeys = true; G.keys = show_touch;
}
void open_quest(int i) {
    if (S.steps[G.level][i] > 2) { say("Terminal mastered. You solved all three challenges here!"); return; }
    open_box(i, quest_at(i), TASK_NONE);
}
void open_task(const Quest *q, TaskFor use, int topic) { open_box(QUESTS_PER_LEVEL, q, use); G.topic = topic; }        // it belongs to no terminal
void close_quest(void) {
    if (G.cur < 0) return;
    if (G.task) { bool right = G.solveAt > 0; G.cur = -1; G.solveAt = 0; G.keys = false; close_task(right); return; }
    int i = G.cur, step = S.steps[G.level][i]; bool solved = G.solveAt > 0; G.cur = -1; G.solveAt = 0; G.keys = false;
    if (!solved) return;
    char m = G.lv->powers[i];
    if (step == 1) { sfx(SFX_GATE); say(i < 3 ? TextFormat("Key %d earned. A gate opened!", i + 1) : "The treasure chest is unlocked!"); }
    else if (step == 2 && m != '.') { sfx(SFX_GATE); G.doing = m; G.doingT0 = game_time(); say(m == '=' ? "Your program works: the bridge is switched on!" : m == '|' ? "Your program works: the security beams are off!" : "Your program works: the vault door is open!"); }
    else { sfx(SFX_PICK); G.hearts = max_hearts(); say(step == 3 ? "Terminal mastered! Your hearts are full again." : "Bonus solved! Your hearts are full again."); }
}

void out_of_hearts(void) {
    G.cur = -1; G.keys = false; G.task = TASK_NONE; if (G.arena) { boss_retry(); return; }
    G.hearts = max_hearts(); G.px = G.cpx = G.lv->sx; G.py = G.cpy = G.lv->sy; G.rx = G.px; G.ry = G.py;
    say("Out of hearts! Back to the start (keys are kept).");
}

static void show_hint(void) {
    const Quest *q = G.quest;
    if (G.hint == 0) { G.hint = 1; set_fb(q->hint1, WHITE_); return; }       // first hint is free
    if (G.hint > 1 || for_free()) { G.hint = 2; set_fb(q->hint2, WHITE_); return; }        // already paid for: read it again
    if (spend_scroll()) { G.hint = 2; set_fb(TextFormat("%s (paid with a hint scroll)", q->hint2), WHITE_); return; }
    if (G.hearts <= 1) { set_fb("Not enough hearts for a stronger hint. You can still try again!", RED_); return; }
    G.hearts--; G.hint = 2;                                                  // stronger hint costs 1 heart
    set_fb(TextFormat("%s (-1 heart)", q->hint2), WHITE_);
}

void submit_answer(double t) {
    const Quest *q = G.quest; char a[64]; norm_text(G.input, a);
    if (!a[0]) { set_fb("Type an answer first.", RED_); return; }
    Verdict v = judge(q, G.input); G.keys = false;                           // the keyboard makes room for the explanation
    if (v.right && G.task) { task_right(); sfx(SFX_CORRECT); set_fb(TextFormat("Correct! %s%s%s", v.say, v.say[0] ? " " : "", q->why), GREEN_); G.solveAt = t; return; }
    if (v.right) {
        int step = ++S.steps[G.level][G.cur], kind = (int)(q - QUESTS[G.level][G.cur]);
        G.fresh = !(S.known[G.level][G.cur] >> kind & 1); G.solved[G.cur] = true; S.keys[G.level] |= 1 << G.cur; S.known[G.level][G.cur] |= 1 << kind;
        sfx(SFX_CORRECT); set_fb(TextFormat("Correct! %s%s%s", v.say, v.say[0] ? " " : "", q->why), GREEN_); G.solveAt = t;
        if (step > 0) on_event(EV_SOLVED);
        return;
    }
    sfx(SFX_WRONG);
    if (v.slip) { set_fb(v.say, GOLD_); return; }
    G.tries++; if (!G.task) on_event(EV_MISTAKE);
    if (G.tries > 1 && !for_free() && --G.hearts <= 0) { out_of_hearts(); return; }
    const char *cost = for_free() ? G.tries < 3 ? "" : "(this one does not count)" : G.tries == 1 ? "(first miss is free)" : "(-1 heart)";
    if (G.tries >= 3) { set_fb(TextFormat("The answer is %s   %s %s", q->answer, q->why, cost), GOLD_); return; }      // nobody gets stuck
    if (!v.say[0]) { snprintf(v.say, sizeof v.say, "Not quite. %s", G.tries == 1 ? q->hint1 : q->hint2); if (G.hint < G.tries) G.hint = G.tries; }
    set_fb(TextFormat("%s %s", v.say, cost), RED_);
}

// layout (virtual 800x440 screen)
static const Rectangle PANEL = {140, 24, 520, 392};
static int code_lines(const char *s) { int n = 1; for (; *s; s++) n += (*s == '\n'); return n; }
static Rectangle wide_btn(int y) { return (Rectangle){160, y, 480, 34}; }
static Rectangle btn(int k, int y) { return (Rectangle){160 + k * 166, y, k == 2 ? 148 : 156, 34}; }
static int layout_y(const Quest *q) { return 24 + 44 + code_lines(q->code) * 19 + 14 + 14 + 22; }   // top of the input box

static void type_letter(int ch) { if (ch >= 32 && ch <= 126 && G.inlen < 60) { G.input[G.inlen++] = (char)ch; G.input[G.inlen] = 0; } }
void update_quest(double t) {
    if (G.cur < 0) return;
    int ch, tapped = keyboard_key(), by = layout_y(G.quest) + 44; Vector2 m = virtual_mouse();
    bool click = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !tapped, over_keys = G.keys;
    bool doCheck = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER), doHint = IsKeyPressed(KEY_TAB), doClose = IsKeyPressed(KEY_ESCAPE);
    if (G.solveAt > 0) {                                          // solved: stays open until the player has read why
        if (t - G.solveAt > .3 && (doCheck || doClose || IsKeyPressed(KEY_SPACE) || (click && CheckCollisionPointRec(m, wide_btn(by))))) { G.more = !doClose; close_quest(); }
        return;
    }
    if (G.waitKeys) {                                             // the W that walked into the terminal is not typing
        while (GetCharPressed() > 0) {}
        G.waitKeys = false;
        for (int k = KEY_SPACE; k <= KEY_GRAVE; k++) if (IsKeyDown(k)) G.waitKeys = true;
    }
    while ((ch = GetCharPressed()) > 0) type_letter(ch);
    if (tapped == '\r') doCheck = true; else if (tapped == '\b' && G.inlen) G.input[--G.inlen] = 0; else type_letter(tapped);
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && G.inlen) G.input[--G.inlen] = 0;
    if (click && show_touch && CheckCollisionPointRec(m, (Rectangle){160, by - 44, 480, 34})) G.keys = !G.keys;     // tap the box to type
    else if (click && !over_keys) {
        if (CheckCollisionPointRec(m, btn(0, by))) doCheck = true;
        if (CheckCollisionPointRec(m, btn(1, by))) doHint = true;
        if (CheckCollisionPointRec(m, btn(2, by))) doClose = true;
    } else if (click && m.y < by - 44) G.keys = false;            // tap the program to put the keyboard away
    if (doClose) { close_quest(); return; }
    if (doHint) show_hint();
    if (doCheck) submit_answer(t);
}

int draw_wrapped(const char *text, int x, int y, int w, int size, Color c, float dy, bool show) {   // simple word wrap, returns line count
    char line[320] = ""; int lines = 0; const char *p = text;
    while (*p) {
        char word[64]; int n = 0; while (*p && *p != ' ' && n < 63) word[n++] = *p++; word[n] = 0; while (*p == ' ') p++;
        char test[320]; snprintf(test, sizeof test, "%s%s%s", line, line[0] ? " " : "", word);
        if (ui_width(test, size) > w && line[0]) { if (show) ui_slide(line, x, y + lines * (size + 4), size, c, dy); lines++; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%s", test);
    }
    if (line[0]) { if (show) ui_slide(line, x, y + lines * (size + 4), size, c, dy); lines++; }
    return lines;
}

void draw_quest(void) {
    if (G.cur < 0) return;
    const Quest *q = G.quest;
    DrawRectangle(0, 0, VIEW_W, VIEW_H, Fade(BLACK, .6f));
    DrawRectangleRounded(PANEL, .04f, 8, (Color){30, 34, 43, 255});
    DrawRectangleRoundedLinesEx(PANEL, .04f, 8, 1, (Color){51, 58, 71, 255});
    ui_bold(q->title, 160, 38, 20, WHITE_);
    const char *kind[] = {"Read the code", "Write the code", "Find the bug"}; const Color kc[] = {{120, 190, 255, 255}, GREEN_, GOLD_};
    const char *tag = G.task == TASK_PRACTICE ? TextFormat("%s  practice", kind[q->kind]) : G.task == TASK_SHIELD ? TextFormat("%s  shield", kind[q->kind])
        : G.task ? TextFormat("%s  %d/%d", kind[q->kind], G.step + 1, G.steps) : TextFormat("%s  %d/3", kind[q->kind], S.steps[G.level][G.cur] + (G.solveAt > 0 ? 0 : 1));
    ui_text(tag, 640 - ui_width(tag, 14), 42, 14, kc[q->kind]);
    int ch = code_lines(q->code) * 19 + 14;
    DrawRectangleRounded((Rectangle){160, 70, 480, ch}, .08f, 6, (Color){15, 18, 24, 255});
    char buf[512]; snprintf(buf, sizeof buf, "%s", q->code); int ln = 0;
    for (char *s = strtok(buf, "\n"); s; s = strtok(NULL, "\n")) {
        ui_mono(TextFormat("%d", ln + 1), 170, 77 + 19 * ln, 15, (Color){92, 100, 122, 255});   // line numbers
        ui_mono(s, 190, 77 + 19 * ln++, 15, (Color){207, 232, 216, 255});
    }
    int y = layout_y(q);
    ui_text(q->prompt, 160, y - 22, 16, WHITE_);
    DrawRectangleRounded((Rectangle){160, y, 480, 34}, .15f, 6, (Color){20, 22, 28, 255});
    DrawRectangleRoundedLinesEx((Rectangle){160, y, 480, 34}, .15f, 6, 2, GREEN_);
    const char *in = G.input; while (ui_mono_width(in, 18) > 456) in++;      // a long answer scrolls to show its end
    ui_mono(in, 170, y + 7, 18, WHITE_);
    if (G.solveAt == 0 && ((int)(box_time() * 2)) % 2) DrawRectangle(171 + ui_mono_width(in, 18), y + 7, 2, 20, GREEN_);
    int by = y + 44;
    if (G.keys) { draw_keyboard(); return; }
    const char *hl = G.hint == 0 ? "Hint [Tab] (free)" : G.hint == 1 ? for_free() ? "Stronger hint [Tab]" : (S.me.have[HINT_SCROLL] ? "Stronger hint (scroll)" : "Stronger hint (-1)") : "Hint again";
    const char *labels[3] = {"Check [Enter]", hl, "Close [Esc]"};
    bool solved = G.solveAt > 0; if (solved) labels[0] = TextFormat("%s [Enter]      +%d XP   +%d coins", G.task == TASK_PRACTICE ? "Next task" : "Continue", G.paidXp, G.paidCoins);
    for (int k = 0; k < (solved ? 1 : 3); k++) {
        Rectangle r = solved ? wide_btn(by) : btn(k, by); bool hot = CheckCollisionPointRec(virtual_mouse(), r);
        DrawRectangleRounded(r, .2f, 6, (Color){20, 22, 28, 255});
        DrawRectangleRoundedLinesEx(r, .2f, 6, 1, hot ? GREEN_ : (Color){51, 58, 71, 255});
        ui_text(labels[k], (int)(r.x + r.width / 2 - ui_width(labels[k], 14) / 2), (int)r.y + 10, 14, WHITE_);
    }
    if (G.fb[0]) { float k = ease_out(progress(box_time() - G.fbT0, .4f)); int size = 15; while (size > 12 && draw_wrapped(G.fb, 0, 0, 480, size, WHITE, 0, false) * (size + 4) > 412 - by - 44) size--;
        draw_wrapped(G.fb, 160, by + 44, 480, size, Fade(G.fbColor, k), 12 * (1 - k), true); }
}
