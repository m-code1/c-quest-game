// Text: loads the TrueType fonts in assets/fonts (falls back to raylib's built-in font if missing).
// Every text size gets its own set of letters, made for the exact number of screen pixels it covers,
// so text is never stretched or shrunk and stays sharp in any window size.
#include "game.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>

enum { UI, BOLD, MONO, FACES };
#define LETTERS 95                             // ASCII 32..126
#define MAX_SIZES 48                           // how many font sizes to keep loaded
#define REF_SIZE 128                           // big size used to measure exact letter widths

typedef struct { unsigned char *data; int len; float adv[LETTERS]; } Face;     // .ttf file + letter widths for a 1 px font
typedef struct { int face, px; Font font; } Sized;
static Face faces[FACES];
static Sized cache[MAX_SIZES];
static int ncache;
static float vs = 1, vx, vy;                   // current view: screen pixel = v + position * vs

static Face load_face(const char *file) {
    Face f = {0}; char p[3][512];
    snprintf(p[0], 512, "assets/fonts/%s", file);                              // run from the project folder
    snprintf(p[1], 512, "%sassets/fonts/%s", GetApplicationDirectory(), file); // assets next to the program
    snprintf(p[2], 512, "%s../assets/fonts/%s", GetApplicationDirectory(), file);
    for (int i = 0; i < 3 && !f.data; i++) if (FileExists(p[i])) f.data = LoadFileData(p[i], &f.len);
    if (!f.data) { TraceLog(LOG_WARNING, "Font %s not found, using the built-in font", file); return f; }
    Font ref = LoadFontFromMemory(".ttf", f.data, f.len, REF_SIZE, NULL, LETTERS);
    if (ref.texture.id == GetFontDefault().texture.id) { UnloadFileData(f.data); return (Face){0}; }   // not a usable font
    for (int i = 0; i < ref.glyphCount; i++) {
        int k = ref.glyphs[i].value - 32;
        if (k >= 0 && k < LETTERS) f.adv[k] = (ref.glyphs[i].advanceX + .5f) / REF_SIZE;
    }
    UnloadFont(ref);
    return f;
}
static void clear_cache(void) {
    rlDrawRenderBatchActive();                 // finish drawing text that still uses these fonts
    for (int i = 0; i < ncache; i++) UnloadFont(cache[i].font);
    ncache = 0;
}
static Font sized_font(int face, int px) {     // the font at exactly px pixels, made the first time it is needed
    const Face *f = &faces[face];
    if (!f->data) return GetFontDefault();
    for (int i = 0; i < ncache; i++) if (cache[i].face == face && cache[i].px == px) return cache[i].font;
    if (ncache == MAX_SIZES) clear_cache();    // only after many window resizes
    Font font = LoadFontFromMemory(".ttf", f->data, f->len, px, NULL, LETTERS);
    for (int i = 0; i < font.glyphCount; i++) {   // raylib cuts letter widths down to whole pixels; round them for even spacing
        int k = font.glyphs[i].value - 32;
        if (k >= 0 && k < LETTERS) font.glyphs[i].advanceX = (int)fmaxf(1, roundf(f->adv[k] * px));
    }
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);   // smooth while moving; no effect on text standing still
    cache[ncache++] = (Sized){face, px, font};
    return font;
}

void fonts_load(void) {
    faces[UI] = load_face("DejaVuSans.ttf"); faces[BOLD] = load_face("DejaVuSans-Bold.ttf"); faces[MONO] = load_face("DejaVuSansMono.ttf");
}
void fonts_unload(void) {
    clear_cache();
    for (int i = 0; i < FACES; i++) if (faces[i].data) { UnloadFileData(faces[i].data); faces[i].data = NULL; }
}
void ui_view(float scale, float x, float y) { vs = scale; vx = x; vy = y; }

static int pixels(int size) { return (int)fmaxf(6, roundf(size * vs)); }
static void draw(int face, const char *t, int x, int y, int size, Color c, float dy) {
    int px = pixels(size);
    Vector2 p = {(roundf(vx + x * vs) - vx) / vs, (roundf(vy + y * vs) - vy) / vs + dy};   // rests on a whole screen pixel
    DrawTextEx(sized_font(face, px), t, p, px / vs, 0, c);
}
static int width(int face, const char *t, int size) {
    int px = pixels(size);
    return (int)ceilf(MeasureTextEx(sized_font(face, px), t, px, 0).x / vs);
}
void ui_text(const char *t, int x, int y, int size, Color c) { draw(UI, t, x, y, size, c, 0); }
void ui_bold(const char *t, int x, int y, int size, Color c) { draw(BOLD, t, x, y, size, c, 0); }
void ui_mono(const char *t, int x, int y, int size, Color c) { draw(MONO, t, x, y, size, c, 0); }
int ui_width(const char *t, int size) { return width(UI, t, size); }
int ui_bold_width(const char *t, int size) { return width(BOLD, t, size); }
int ui_mono_width(const char *t, int size) { return width(MONO, t, size); }

// ---------- moving text ----------
float progress(double age, float secs) { return age <= 0 ? 0 : age >= secs ? 1 : (float)(age / secs); }
float ease_out(float k) { k = 1 - k; return 1 - k * k * k * k; }
float ease_in(float k) { return k * k * k; }
float ease_back(float k) { k -= 1; return 1 + 2.70158f * k * k * k + 1.70158f * k * k; }

void ui_slide(const char *t, int x, int y, int size, Color c, float dy) { draw(UI, t, x, y, size, c, dy); }
void center_slide(const char *t, int cx, int y, int size, Color c, float dy) { draw(UI, t, cx - width(UI, t, size) / 2, y, size, c, dy); }

// Each letter rises, grows and fades in a moment after the one before it
void center_letters(const char *t, int cx, int y, int size, Color c, double age, float dy) {
    const float GAP = .032f, TIME = .55f;                      // seconds between letters, seconds per letter
    int px = pixels(size); Font f = sized_font(BOLD, px); float k0 = px / (float)f.baseSize / vs;
    float pen = (roundf(vx + (cx - width(BOLD, t, size) / 2) * vs) - vx) / vs, top = (roundf(vy + y * vs) - vy) / vs + dy;
    for (int i = 0; t[i]; i++) {
        int g = GetGlyphIndex(f, t[i]); float adv = (f.glyphs[g].advanceX ? f.glyphs[g].advanceX : f.recs[g].width) * k0;
        float k = progress(age - i * GAP, TIME);
        if (k > 0 && t[i] != ' ') {
            float grow = k >= 1 ? 1 : .4f + .6f * ease_back(k), h = px / vs;
            Color col = c; col.a = (unsigned char)(c.a * fminf(1, k * 2.5f));
            Vector2 p = {pen + adv / 2 * (1 - grow), top + h * .6f * (1 - grow) + (1 - ease_out(k)) * size * .5f};    // grow around the letter's middle
            DrawTextCodepoint(f, t[i], p, h * grow, col);
        }
        pen += adv;
    }
}
