// Pixel art of the classes. One letter = one color (see hero_color in hero_art.c). The side view looks to the left.
// o outline   H h hair or helmet and its shade   A a B outfit, light, shade   T trim   f F face and its shade   C second color
// G sleeve   L legs   l boots   w e eye   E glowing eye   d dark
#include "game.h"

const char *HERO_FRONT[CLASSES][14] = {
  [WARRIOR] = {
    "....ooooo....", "...oHHHHHo...", "..oHHhHHhHo..", "..oHhHHHhHo..", "..oTTTTTTTo..", "..offffffFo..", "..ofwfffwFo..",
    "..ofefffeFo..", "...oFfffFo...", ".oaaoFFFoaao.", ".oaAAaTaAAao.", ".oGoAATAAoGo.", ".ofoTTTTTofo.", "..ooBBoBBoo.." },
  [ARCHER] = {
    ".........oo..", "....oooooCCo.", "...oHHHHoCo..", "..oHHHHHHCHo.", ".ohhhhhhhhho.", "..oCfffffCo..", "..oCwfffwCo..",
    "..oCefffeCo..", "..oCoFffoCo..", "...oaAAAao...", "..oaAATAAao..", "..oGoAAAoGo..", "..ofoTTTofo..", "...oBBBBBo..." },
  [ASSASSIN] = {
    "......o......", "....ooHoo....", "...oHHHHHo...", "..oHHHHHHHo..", "..oHhhhhhHo..", "..oHhFFFhHo..", "..oHEFFFEHo..",
    "..oHhCCChHo..", "...oCCCCCo...", "..oTTTTTTTo..", "...oAaAaAo...", "..oGoAAAoGo..", "..oGoTTToGo..", "...oBBoBBo..." },
  [KNIGHT] = {
    "......T......", ".....TTT.....", "...ooHTHoo...", "..oHCHHHHHo..", "..oHCHHHHHo..", "..ohhhhhhho..", "..odEdddEdo..",
    "..oHdHdHdHo..", "..ohHHHHHho..", ".oaaohhhoaao.", "oaAAaAAAaAAao", "oGGoAATAAoGGo", ".oGoTTTTToGo.", "..ooBBoBBoo.." },
};
const char *HERO_BACK[CLASSES][14] = {
  [WARRIOR] = {
    "....ooooo....", "...oHHHHHo...", "..oHHhHHhHo..", "..oHhHHHhHo..", "..oTTTTTTTo..", "..oHHHTHHHo..", "..oHhHTHhHo..",
    "..oHHhHhHHo..", "...ohHHHho...", ".oaaohhhoaao.", ".oaAAAAAAAao.", ".oGoAABAAoGo.", ".ofoTTTTTofo.", "..ooBBoBBoo.." },
  [ARCHER] = {
    "..oo.........", ".oCCooooo....", "..oCoHHHHo...", ".oHCHHHHHHo..", ".ohhhhhhhhho.", "..oCCCCCCCo..", "..oCCCCCCCo..",
    "..oCCCCCCCo..", "..ooCCCCCoo..", "...oaCCCTlo..", "..oaAACATlGo.", "..oGoACTloGo.", "..ofoTTlofo..", "...oBBBBBo..." },
  [ASSASSIN] = {
    "......o......", "....ooHoo....", "...oHHHHHo...", "..oHHHHHHHo..", "..oHHHhHHHo..", "..oHHHhHHHo..", "..oHHhHhHHo..",
    "..oHhHHHhHo..", "...oCCCCCo...", "..oTTTCTTTo..", "...oAACAAo...", "..oGoACAoGo..", "..oGoTTToGo..", "...oBBoBBo..." },
  [KNIGHT] = {
    "......T......", ".....TTT.....", "...ooHTHoo...", "..oHHHTHHHo..", "..oHHHTHHHo..", "..ohhhhhhho..", "..oHHHHHHHo..",
    "..oHHHHHHHo..", "..ohHHHHHho..", ".oaaohhhoaao.", "oaAATTTTTAAao", "oGGoTTTTToGGo", ".oGoTTTTToGo.", "..ooTTTTToo.." },
};
const char *HERO_SIDE[CLASSES][14] = {
  [WARRIOR] = {
    "....ooooo....", "...oHHHHHo...", "..oHHhHHhHo..", "..oHhHHHhHo..", "..oTTTTTTTo..", "..offffFHHo..", "..owfffFhHo..",
    "..oefffFHho..", "...offfFoo...", "...oaaAAao...", "...oAATAAo...", "...oAoaGoo...", "...oTToffo...", "...oBBoBBo..." },
  [ARCHER] = {
    ".........oo..", "....oooooCCo.", "...oHHHHHoCo.", "..oHHHHHHHCo.", ".ohhhhhhhho..", "..offffCCCo..", "..owfffCCCo..",
    "..oefffCCCo..", "...offfoCCo..", "...oaAAAoCo..", "...oAAAATo...", "...oAoaGoTo..", "...oTToffo...", "...oBBBBo...." },
  [ASSASSIN] = {
    "......oo.....", "....ooHHoo...", "...oHHHHHHo..", "..oHHHHHHHo..", "..ohhhHHHHo..", "..oFFFhHHHo..", "..oEFFhHHHo..",
    "..oCCChHHo...", "...oCCCCCo...", "...oTTTTTo...", "...oAAaAo....", "...oAoaGo....", "...oTToGo....", "...oBBoBBo..." },
  [KNIGHT] = {
    ".......TT....", "......TTTT...", "...ooHTTToT..", "..oCHHHHHHo..", "..oCHHHHHHo..", "..ohhhhhhho..", "..oEdddHHHo..",
    "..oHdHdHHHo..", "..ohHHHHhho..", "...oaaaAAo...", "..oaaAAaAao..", "...oAoaGGo...", "...oTToGGo...", "...oBBoBBo..." },
};
const char *HERO_FEET[CLASSES][2][3] = {                 // from the front and from the side: standing, step 1, step 2
  [WARRIOR]  = { {"..ollo.ollo..", "..ollo.oo....", "...oo.ollo..."}, {"...ollollo...", "...ollollo...", "..ollo..ollo."} },
  [ARCHER]   = { {"...ollollo...", "...ollooo....", "....oollo...."}, {"...ollollo...", "...ollollo...", "..ollo..ollo."} },
  [ASSASSIN] = { {"...olo.olo...", "...olo.oo....", "....oo.olo..."}, {"...olo.olo...", "....olloo....", "..olo...olo.."} },
  [KNIGHT]   = { {"..ollo.ollo..", "..ollo.oo....", "...oo.ollo..."}, {"...ollollo...", "...ollollo...", "..ollo..ollo."} },
};

// ---------- things worn on the head (1 main, 2 light, 3 dark) ----------
const char *HELM_ART[3][8] = {                           // the warrior's helmet: front, back, side
  {"....ooooo....", "...o12111o...", "..o1211111o..", "..o1211111o..", "..o3333333o..", "..o1.....1o..", "..o1.....1o..", "..o3.....3o.."},
  {"....ooooo....", "...o12111o...", "..o1211111o..", "..o1211111o..", "..o3333333o..", "..o1111111o..", "..o1111111o..", "..o3333333o.."},
  {"....ooooo....", "...o12111o...", "..o1211111o..", "..o1211111o..", "..o3333333o..", "..o1...1111o.", "..o....1111o.", "......o3333o."},
};
const char *ORNAMENT[6][6] = {                           // drawn over the top of the head, 13 wide
  {0},
  {"", "", "......2......", ".....222.....", "......2......", ""},                                             // star
  {".........22..", "........221..", "........21...", ".......21....", "", ""},                                 // feather
  {"oo.........oo", "o2o.......o2o", "o22o.....o22o", ".o22.....22o.", "..oo.....oo..", ""},                   // horns
  {"...2..2..2...", "...1o1o1o1...", "...1111111...", "...3333333...", "", ""},                               // crown
  {"", "", "", "......2......", ".....212.....", "......2......"},                                             // gem
};
const char *SHIELD_ART[8] = {"oooooo", "o2111o", "o2211o", "o1231o", "o1131o", "o1113o", ".o13o.", "..oo.."};

// ---------- small pictures for the inventory: see Gear.look for accessories and consumables ----------
const char *ICON_ART[][10] = {
  {"..........", "...22.....", "..o11o....", "..o11o....", "..oooo....", ".o1331o...", ".o3..3o...", ".o1..1o...", "..o11o....", "...oo....."},   // ring
  {"...oooo...", "..o1111o..", ".o121111o.", "o12133111o", "o12131111o", "o11131111o", "o11133113o", ".o111113o.", "..o1333o..", "...oooo..."},   // coin
  {"..oooo....", "..o11o....", "..o12o....", "..o12o....", "..o112ooo.", "..o11111oo", ".oo111111o", ".o3333333o", ".oooooooo.", ".........."},   // boots
  {"..........", "..........", "..........", "o........o", "oooo..oooo", "o22ooo22oo", "o12o.o12o.", "o11o.o11o.", ".oo...oo..", ".........."},  // glasses
  {"....oo....", "...o33o...", "....oo....", "...o22o...", "..o2211o..", ".o221111o.", ".o211113o.", "..o1133o..", "...o13o...", "....oo...."},   // charm
  {"o........o", ".o......o.", "..o....o..", "..oo..oo..", ".o11oo11o.", ".o1211113o", ".o111111o.", "..o1113o..", "...o13o...", "....oo...."},   // amulet
  {".......oo.", ".....oo22o", "....o2212o", "...o22112o", "..o221123o", "..o21123o.", ".o21123o..", ".o3333o...", "o3oooo....", "o........."},   // feather
  {"..o.oo.o..", "..o.oo.o..", ".oooooooo.", "oo122211oo", ".o123321o.", ".o123321o.", "oo112211oo", ".oooooooo.", "..o.oo.o..", "..o.oo.o.."},   // chip
  {"...oooo...", "...o33o...", "...oooo...", "...o..o...", "..o2..1o..", ".o211111o.", ".o211113o.", ".o111133o.", "..o3333o..", "...oooo..."},   // potion
  {".oooooooo.", "o23222232o", ".oo1111oo.", "..o3331o..", "..o1111o..", "..o3313o..", "..o1111o..", ".oo1111oo.", "o23222232o", ".oooooooo."},   // scroll
  {".oo.oo.oo.", "o11oooo11o", "o12111111o", "oo121111oo", ".o121113o.", ".o121113o.", ".o111133o.", ".o111133o.", ".o333333o.", ".oooooooo."},   // body armor
};
