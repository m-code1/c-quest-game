// Sound effects: made with math when the game starts, so there are no sound files to load
#include "game.h"
#include <math.h>

#define RATE 44100                             // samples per second
typedef struct { float from, to, secs, vol; char wave; } Note;    // pitch slides from -> to (Hz); wave: 's' soft, 'q' buzzy, 'n' noise

// edit me: each sound is a short list of notes played one after another
static const Note RECIPES[SFX_COUNT][5] = {
    [SFX_SHOOT]   = {{1100, 420, .11f, .30f, 'q'}},
    [SFX_HIT]     = {{2600, 500, .10f, .50f, 'n'}, {220, 90, .10f, .60f, 's'}},
    [SFX_HURT]    = {{320, 90, .28f, .45f, 'q'}},
    [SFX_CORRECT] = {{523, 523, .09f, .55f, 's'}, {659, 659, .09f, .55f, 's'}, {784, 784, .26f, .55f, 's'}},
    [SFX_WRONG]   = {{196, 190, .13f, .32f, 'q'}, {147, 138, .24f, .32f, 'q'}},
    [SFX_GATE]    = {{400, 1400, .16f, .35f, 'n'}, {392, 784, .24f, .55f, 's'}},
    [SFX_WIN]     = {{523, 523, .11f, .55f, 's'}, {659, 659, .11f, .55f, 's'}, {784, 784, .11f, .55f, 's'}, {1047, 1047, .45f, .60f, 's'}},
    [SFX_CLICK]   = {{700, 900, .05f, .35f, 's'}},
    [SFX_PICK]    = {{880, 880, .07f, .50f, 's'}, {1319, 1319, .20f, .50f, 's'}},
    [SFX_PUSH]    = {{180, 120, .12f, .45f, 'n'}},
    [SFX_ZAP]     = {{1400, 200, .18f, .35f, 'q'}},
};
static Sound sounds[SFX_COUNT];
static bool ready;

Wave sfx_wave(Sfx id) {                        // turn a recipe into sound samples
    const Note *n = RECIPES[id]; int total = 0, k = 0;
    for (int i = 0; i < 5; i++) total += (int)(n[i].secs * RATE);
    short *out = MemAlloc(total * sizeof *out);
    float phase = 0, noise = 0;
    for (int i = 0; i < 5; i++) {
        int len = (int)(n[i].secs * RATE);
        for (int j = 0; j < len; j++) {
            float f = (float)j / len; phase += (n[i].from + (n[i].to - n[i].from) * f) / RATE;
            if (phase >= 1) { phase -= 1; noise = GetRandomValue(-1000, 1000) / 1000.f; }
            float v = n[i].wave == 'n' ? noise : n[i].wave == 'q' ? (phase < .5f ? .7f : -.7f)
                    : .8f * sinf(phase * 2 * PI) + .2f * sinf(phase * 4 * PI);
            float fade = fminf(1, j / (RATE * .004f)) * (1 - f) * (1 - f * .5f);      // quick start, smooth end: no clicks
            out[k++] = (short)(v * fade * n[i].vol * 32000);
        }
    }
    return (Wave){.frameCount = total, .sampleRate = RATE, .sampleSize = 16, .channels = 1, .data = out};
}

void sounds_load(void) {
    InitAudioDevice();
    ready = IsAudioDeviceReady();              // no speakers or sound card: the game just stays silent
    for (int i = 0; ready && i < SFX_COUNT; i++) { Wave w = sfx_wave(i); sounds[i] = LoadSoundFromWave(w); UnloadWave(w); }
}
void sounds_unload(void) {
    if (!ready) return;
    for (int i = 0; i < SFX_COUNT; i++) UnloadSound(sounds[i]);
    CloseAudioDevice(); ready = false;
}
void sfx(Sfx id) { if (ready && S.sound) PlaySound(sounds[id]); }
