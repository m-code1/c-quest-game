// The five guardians, one for each world. Edit freely.
//   hp     hits points for EACH phase; a phase starts with a shield, and the shield only falls when you solve a challenge
//   art    the left half of the picture (the right half is its mirror): o outline, 1 main, 2 light, 3 dark, w white, e black, r red, y gold
//   map    the arena: # wall, . floor, T a terminal (four of them), P where you start (the guardian starts at the top)
#include "game.h"

#define WALL "####################"
#define OPEN "#..................#"
#define TERM "#.T..............T.#"
#define START "#.........P........#"

const Guardian GUARDIANS[FIGHTS] = {
    {"Semicolon Slime", "Core of Syntax", "one more heart", "It jumps to where you stand. Leave the red floor before it lands!",
        260, 3, 150, 100, {.hearts = 1}, {0x4fbf5a, 0xb8f58a, 0x237a3a}, 5, 8, 16,
        {"......oo", "....oo22", "...o2221", "..o22111", "..o21111", ".o21ww11", ".o21we11", ".o111111", "o1111111", "o1111111", "o1111111", "o1111111", "o1111111", "o3111111", ".o333111", "..oooooo"},
        {WALL, OPEN, TERM, "#.....#......#.....#", OPEN, OPEN, OPEN, "#.....#......#.....#", TERM, START, WALL}},
    {"Off-by-one Ogre", "Core of Logic", "+4 power", "It charges in a straight line, and always one step too far. Step aside!",
        400, 3, 220, 150, {.power = 4}, {0x6b8fd6, 0xb9d4ff, 0x33508f}, 5, 8, 16,
        {"..o.....", ".o2o....", ".o2ooooo", "..oo2221", "..o22111", "..o1ww11", "..o1we11", "..o11133", "..o1w333", "...o1rrr", ".ooo3333", "o22o2111", "o21o1y11", "o11o1111", ".oo.o333", "....oooo"},
        {WALL, OPEN, TERM, OPEN, OPEN, OPEN, OPEN, OPEN, TERM, START, WALL}},
    {"Infinite Looper", "Core of Memory", "+6% critical hits", "It runs around you and never stops. Look for the gaps between its shots.",
        560, 3, 300, 200, {.crit = 6}, {0xb84dff, 0xe6b8ff, 0x5a1f8a}, 5, 8, 16,
        {".....ooo", "...oo222", "..o22211", ".o221ooo", ".o21o...", "o21o..oo", "o21o.oww", "o21o.owr", "o11o.owr", "o11o.oww", "o11o..oo", ".o11o...", ".o111ooo", "..o11113", "...oo333", ".....ooo"},
        {WALL, OPEN, TERM, OPEN, "#......##..##......#", OPEN, "#......##..##......#", OPEN, TERM, START, WALL}},
    {"Segfault Dragon", "Core of Flow", "+8% defense", "It flies over the top wall and breathes fire. Stand where the floor stays dark.",
        720, 3, 380, 250, {.defense = 8}, {0xe5552d, 0xffb25a, 0x8a1f1a}, 4.5f, 12, 14,
        {"..........o.", "oo.......o2o", "o2oo.....o2o", "o322oo..oo11", "o3322oooo211", "o33322o22111", "o3o332o1yy11", "oo.o33o1ye11", "....o3o11111", ".....oo21133", "......o1w1e3", "......o1wwww", ".......orrrr", "........oooo"},
        {WALL, OPEN, TERM, OPEN, OPEN, "#....#........#....#", OPEN, OPEN, TERM, START, WALL}},
    {"Null King", "Crown of Null", "+5 power", "He points at nothing, and then it is gone. Everything you learned comes together here.",
        900, 5, 600, 500, {.power = 5}, {0x3a3f66, 0x8f9ad6, 0x1a1c36}, 4.5f, 8, 19,
        {"..y...y.", "..yy.yyy", "..yyyyyy", "..yryyyr", "..oooooo", ".o222111", ".o21oooo", ".o2oeeee", ".o1oewwe", ".o1oewwe", ".o1oeeee", ".o11oeee", "oo211ooo", "o2211111", "o2111111", "o2111311", "o1311131", "o3o13o13", "oo.oo.oo"},
        {WALL, OPEN, TERM, OPEN, "#....#........#....#", OPEN, "#....#........#....#", OPEN, TERM, START, WALL}},
};
