// On-screen keyboard for typing answers (and your name) on a touch screen: every sign that C needs
#include "game.h"
#include <ctype.h>

// edit me: 13 keys per row, without and with Shift. In the last row the letters s, d and e stand for Space, Done (hide) and Enter
static const char *KEYS[2][5] = {
    {"1234567890-=\b", "qwertyuiop()*", "asdfghjkl;'\"&", "^zxcvbnm,.<>/", "{}[]+%!sssdee"},
    {"1234567890_~\b", "QWERTYUIOP()*", "ASDFGHJKL:\\\"|", "^ZXCVBNM,.<>?", "{}[]#$@sssdee"} };
static const float W = VIEW_W / 13.f, H = 30, TOP = 288;
static bool shift;

static bool special(int row, char k) { return row == 4 && (k == 's' || k == 'd' || k == 'e'); }
static int wide(int row, int col) { int n = 1; const char *r = KEYS[0][row]; if (special(row, r[col])) while (col + n < 13 && r[col + n] == r[col]) n++; return n; }

int keyboard_key(void) {
    Vector2 m = virtual_mouse();
    bool on = typing_name() ? show_touch : G.keys && G.cur >= 0 && G.solveAt == 0;
    if (!on || !IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || m.y < TOP || m.y >= TOP + 5 * H || m.x < 0 || m.x >= VIEW_W) return 0;
    int row = (int)((m.y - TOP) / H), col = (int)(m.x / W); char k = KEYS[shift][row][col]; sfx(SFX_CLICK);
    if (row == 3 && col == 0) { shift = !shift; return 0; }
    if (special(row, k)) { if (k == 'd') G.keys = false; return k == 's' ? ' ' : k == 'e' ? '\r' : 0; }
    if (isupper((unsigned char)k)) shift = false;              // one capital, then small letters again
    return k;
}
void draw_keyboard(void) {
    DrawRectangle(0, TOP - 4, VIEW_W, VIEW_H - TOP + 4, (Color){14, 16, 22, 255});
    for (int row = 0; row < 5; row++) for (int col = 0; col < 13; col += wide(row, col)) {
        char k = KEYS[shift][row][col]; Rectangle r = {col * W + 2, TOP + row * H + 2, W * wide(row, col) - 4, H - 4};
        bool sp = special(row, k), sh = row == 3 && !col, hot = IsMouseButtonDown(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(virtual_mouse(), r);
        DrawRectangleRounded(r, .25f, 4, hot || (sh && shift) ? (Color){76, 208, 138, 255} : sp || sh || k == '\b' ? (Color){58, 66, 84, 255} : (Color){38, 43, 55, 255});
        const char *t = sh ? "Shift" : k == '\b' ? "Del" : !sp ? TextFormat("%c", k) : k == 's' ? "Space" : k == 'd' ? "Hide" : typing_name() ? "Save" : "Check";
        int size = sp || sh || k == '\b' ? 14 : 18; Color c = {236, 235, 230, 255};
        if (size == 18) ui_mono(t, (int)(r.x + r.width / 2 - ui_mono_width(t, 18) / 2), (int)r.y + 3, 18, c); else center_text(t, (int)(r.x + r.width / 2), (int)r.y + 5, 14, c);
    }
}
