// The character classes, their skins, and every item. Edit freely, but never change or reuse the id of an item: ids are in the save file.
#include "game.h"
#define ALL 31
#define C(c) (1 << (c))

const char *RARITY_NAME[] = {"Common", "Uncommon", "Rare", "Epic", "Legendary"};
const char *CATEGORY_NAME[] = {"Weapons", "Wands", "Armor", "Shields", "Accessories", "Consumables"};

// name, slot, classes; for weapons also: shot, seconds between attacks, range, speed, how close is a hit, bugs it goes through
const TypeDef TYPES[ITEM_TYPES] = {
    [T_WAND]     = {"Wand", WEAPON, C(WIZARD), SHOT_MAGIC, .35f, 300, 9, 28},
    [T_SWORD]    = {"Sword", WEAPON, C(WARRIOR) | C(KNIGHT), SHOT_SLASH, .38f, 100, 8, 36},
    [T_AXE]      = {"Axe", WEAPON, C(WARRIOR), SHOT_SLASH, .46f, 100, 8, 38},
    [T_HEAVY]    = {"Heavy weapon", WEAPON, C(WARRIOR), SHOT_SLASH, .58f, 104, 7, 42},
    [T_BOW]      = {"Bow", WEAPON, C(ARCHER), SHOT_ARROW, .42f, 460, 14, 26},
    [T_CROSSBOW] = {"Crossbow", WEAPON, C(ARCHER), SHOT_ARROW, .58f, 520, 16, 26, 1},
    [T_DAGGER]   = {"Dagger", WEAPON, C(ASSASSIN), SHOT_STAB, .22f, 92, 10, 32},
    [T_STARS]    = {"Light weapon", WEAPON, C(ASSASSIN), SHOT_STAR, .28f, 200, 12, 26},
    [T_CLOTH]    = {"Robe", ARMOR, C(WIZARD)},                    [T_LEATHER] = {"Light armor", ARMOR, C(ARCHER) | C(ASSASSIN)},
    [T_MAIL]     = {"Medium armor", ARMOR, C(WARRIOR)},           [T_PLATE]   = {"Heavy armor", ARMOR, C(KNIGHT)},
    [T_HAT]      = {"Hat", HELMET, C(WIZARD)},                    [T_HOOD]    = {"Hood", HELMET, C(ARCHER) | C(ASSASSIN)},
    [T_HELM]     = {"Helmet", HELMET, C(WARRIOR) | C(KNIGHT)},    [T_CROWN]   = {"Crown", HELMET, ALL},
    [T_SHIELD]   = {"Shield", SHIELD, C(KNIGHT)},                 [T_CHARM]   = {"Accessory", ACCESSORY, ALL},
    [T_USE]      = {"Consumable", CONSUMABLE, ALL},
};

const ClassDef HEROES[CLASSES] = {
    [WIZARD]   = {"Wizard", "Magic from a safe distance", "The hero you started with. Wand shots fly far across the room.",
                  "Star burst", "Eight magic shots fly in every direction.", 7, 3, 10, 0, 0, 100, {20, 30, 0, 0, 0}, 3, 70},
    [WARRIOR]  = {"Warrior", "Balanced physical fighter", "Strong up close, with an extra heart. Uses swords, axes and heavy weapons.",
                  "Whirlwind", "Spin around and strike every bug next to you, with extra power.", 6, 4, 12, 10, 5, 100, {1, 36, 0, 0, 0}, 3, 80},
    [ARCHER]   = {"Archer", "Ranged attacks and mobility", "Quick on foot. Arrows reach across the whole room.",
                  "Piercing arrow", "One arrow with double power goes through every bug in its way.", 6, 3, 9, 0, 10, 115, {9, 33, 0, 0, 0}, 4, 60},
    [ASSASSIN] = {"Assassin", "Fast, with critical attacks", "The fastest hero. Weak hits, but many of them do double damage.",
                  "Shadow dash", "Dash three steps ahead. Bugs on the way take a critical hit.", 5, 3, 8, 0, 35, 130, {14, 33, 0, 0, 0}, 1, 45},
    [KNIGHT]   = {"Knight", "High defense and protection", "Five hearts, and the shield blocks many bites. Slow but hard to stop.",
                  "Shield wall", "For 4 seconds nothing hurts you, and bugs that touch you get hit.", 10, 5, 9, 20, 0, 88, {1, 39, 0, 55, 0}, 2, 95},
};

// hearts, power, defense (percent of bites blocked), crit (percent of double hits), speed, range (pixels), cool (percent faster ability), xp, coins (percent more)
const Gear GEAR[] = {
    // ---------- weapons ----------
    {1,  "Training sword", "Wood, but it has taught many heroes.", T_SWORD, COMMON, {0}, {0}, 0, {0xc9a56b, 0xe8cf9a, 0x7a5a30}},
    {2,  "Iron sword", "Sharp on both sides, like a double.", T_SWORD, UNCOMMON, {.power = 3}, {NEED_LEVEL, 3}, 80, {0xaab3c8, 0xe6ecf7, 0x5a6478}},
    {3,  "Crystal blade", "Cut from the walls of the Crystal Caves.", T_SWORD, RARE, {.power = 6, .crit = 5}, {NEED_WORLD, 2}, 0, {0x6fd3f0, 0xd8f7ff, 0x2a6a9a}},
    {4,  "Magma sword", "It never cools down. Not even in the rain.", T_SWORD, EPIC, {.power = 10, .crit = 5}, {NEED_WORLD, 4}, 0, {0xff7a2a, 0xffe08a, 0x8a2508}},
    {5,  "Citadel sword", "Forged above the clouds. The big bug guarded it.", T_SWORD, LEGENDARY, {.power = 14, .crit = 10}, {NEED_BOSS, 1}, 0, {0xffd54a, 0xfff6c8, 0x9a6a10}},
    {6,  "Woodcutter's axe", "Good for trees. Better for bugs.", T_AXE, COMMON, {.power = 2}, {0}, 40, {0x9aa4b8, 0xd5dbe8, 0x5a3b1a}},
    {7,  "Battle axe", "Two blades: one for the bug, one for its friend.", T_AXE, RARE, {.power = 8}, {NEED_LEVEL, 8}, 220, {0x8fb0e8, 0xe0ecff, 0x34508a}},
    {8,  "Stone hammer", "Slow, but nothing stands up again.", T_HEAVY, UNCOMMON, {.power = 6, .speed = -4}, {NEED_LEVEL, 5}, 120, {0x8a8f9c, 0xc3c8d4, 0x4a4f5c}},
    {9,  "Short bow", "Small, light and always ready.", T_BOW, COMMON, {0}, {0}, 0, {0xb07a3c, 0xd9a866, 0x6a4418}},
    {10, "Hunter's bow", "Made of old oak. Its arrows fly far.", T_BOW, UNCOMMON, {.power = 3, .range = 40}, {NEED_LEVEL, 3}, 80, {0x4f9a4a, 0x9fe08a, 0x24542a}},
    {11, "Crossbow", "Its bolts go through a bug and hit the next one.", T_CROSSBOW, RARE, {.power = 7}, {NEED_LEVEL, 8}, 220, {0x8a5a2b, 0xc9a56b, 0x3b2f10}},
    {12, "Crystal bow", "The string sings when you let go.", T_BOW, RARE, {.power = 6, .crit = 5}, {NEED_WORLD, 2}, 0, {0x6fd3f0, 0xd8f7ff, 0x2a6a9a}},
    {13, "Magma bow", "Arrows leave a trail of sparks.", T_BOW, EPIC, {.power = 10, .crit = 5}, {NEED_WORLD, 4}, 0, {0xff7a2a, 0xffe08a, 0x8a2508}},
    {14, "Old dagger", "Small, quiet and quick.", T_DAGGER, COMMON, {0}, {0}, 0, {0xaab3c8, 0xe6ecf7, 0x5a3b1a}},
    {15, "Twin daggers", "One for each hand, so you never wait.", T_DAGGER, UNCOMMON, {.power = 3, .crit = 5}, {NEED_LEVEL, 3}, 80, {0x9fe08a, 0xe2ffd8, 0x2f6b3a}, 1},
    {16, "Throwing stars", "For bugs that are not close enough yet.", T_STARS, RARE, {.power = 6}, {NEED_WORLD, 2}, 0, {0x6fd3f0, 0xd8f7ff, 0x2a6a9a}},
    {17, "Shadow fangs", "You hear them only when it is too late.", T_DAGGER, EPIC, {.power = 9, .crit = 10}, {NEED_WORLD, 4}, 0, {0xb84dff, 0xf0d0ff, 0x3a1060}, 1},
    {18, "Sky bow", "It shoots as straight as a pointer.", T_BOW, LEGENDARY, {.power = 14, .crit = 10}, {NEED_BOSS, 1}, 0, {0xffd54a, 0xfff6c8, 0x9a6a10}},
    {19, "Night's edge", "Two blades, no return value.", T_DAGGER, LEGENDARY, {.power = 13, .crit = 12}, {NEED_BOSS, 1}, 0, {0xffd54a, 0xfff6c8, 0x3a2a60}, 1},
    {25, "Citadel hammer", "One swing, one clean compile.", T_HEAVY, LEGENDARY, {.power = 18, .crit = 6}, {NEED_BOSS, 1}, 0, {0xffd54a, 0xfff6c8, 0x9a6a10}},
    // ---------- wands ----------
    {20, "Moon staff", "Your first staff, with a small moon at the end.", T_WAND, COMMON, {0}, {0}, 0, {0x4aa8ff, 0xe8f8ff, 0x3d7fe0}},
    {21, "Ember wand", "Warm in the hand, hot at the other end.", T_WAND, UNCOMMON, {.power = 3}, {NEED_LEVEL, 3}, 80, {0xff8a3a, 0xffe9b0, 0xc84a1a}},
    {22, "Crystal wand", "Cold light from the Crystal Caves.", T_WAND, RARE, {.power = 6, .crit = 5}, {NEED_WORLD, 2}, 0, {0x5ff0d8, 0xe0fff8, 0x1f9a8a}},
    {23, "Void wand", "It points at nothing, and nothing points back.", T_WAND, EPIC, {.power = 10, .cool = 15}, {NEED_WORLD, 4}, 0, {0xb84dff, 0xf4dcff, 0x6a1fb0}},
    {24, "Star wand", "A real star. Do not look straight at it.", T_WAND, LEGENDARY, {.power = 14, .crit = 10}, {NEED_BOSS, 1}, 0, {0xffd54a, 0xfffbe0, 0xd99a1a}},
    // ---------- armor and helmets ----------
    {30, "Apprentice robe", "Purple, and full of pockets.", T_CLOTH, COMMON, {0}, {0}, 0, {0x5b2398, 0x8a45d0, 0x3d1670}},
    {31, "Rune robe", "The signs on it are old C code.", T_CLOTH, UNCOMMON, {.defense = 6, .power = 1}, {NEED_LEVEL, 4}, 90, {0x1f6a8a, 0x3fb0d0, 0x124058}, 1},
    {32, "Moon robe", "Bugs bite, but only find moonlight.", T_CLOTH, EPIC, {.defense = 10, .hearts = 1}, {NEED_WORLD, 3}, 0, {0xb8c4e8, 0xf0f4ff, 0x6a78a8}, 1},
    {33, "Traveler's leather", "Light, soft and well worn.", T_LEATHER, COMMON, {0}, {0}, 0, {0x8a5a2b, 0xb98a50, 0x5a3b1a}},
    {34, "Ranger's leather", "Made for people who are never where the bite lands.", T_LEATHER, UNCOMMON, {.defense = 8, .speed = 3}, {NEED_LEVEL, 4}, 90, {0x3a6a4a, 0x6fae7a, 0x22402c}, 1},
    {35, "Shadow suit", "Darker than the Void Fortress at night.", T_LEATHER, EPIC, {.defense = 12, .crit = 6}, {NEED_WORLD, 3}, 0, {0x34284a, 0x6a4a9a, 0x1c1428}, 1},
    {36, "Padded vest", "Better than a shirt.", T_MAIL, COMMON, {0}, {0}, 0, {0x9a4a3a, 0xc87a5a, 0x5a2a22}},
    {37, "Chain mail", "A linked list you can wear.", T_MAIL, UNCOMMON, {.defense = 10}, {NEED_LEVEL, 4}, 90, {0x8a93a8, 0xc8d0e0, 0x4a5268}, 1},
    {38, "Dragon scales", "No dragon was asked. It was a very big bug.", T_MAIL, EPIC, {.defense = 16, .power = 2}, {NEED_WORLD, 3}, 0, {0x2f8a5a, 0x8aeab0, 0x154a30}, 1},
    {39, "Old plate armor", "Heavy, but it has never failed.", T_PLATE, COMMON, {0}, {0}, 0, {0x8a93a8, 0xc8d0e0, 0x4a5268}},
    {40, "Steel plate", "Polished until you can see your code in it.", T_PLATE, UNCOMMON, {.defense = 8}, {NEED_LEVEL, 4}, 110, {0x6f8fc0, 0xc0d8ff, 0x34507a}, 1},
    {41, "Void plate", "Bites fall into it and never come out.", T_PLATE, EPIC, {.defense = 14, .hearts = 1}, {NEED_WORLD, 3}, 0, {0x4a3a6a, 0x9a7ad0, 0x261a3a}, 1},
    {45, "Star hat", "A hat with its own little star.", T_HAT, UNCOMMON, {.power = 2}, {NEED_WORLD, 1}, 0, {0x24508a, 0x5a9ae0, 0x143058}, 1},
    {46, "Feather cap", "The feather helps. Nobody knows why.", T_HOOD, UNCOMMON, {.speed = 5}, {NEED_WORLD, 1}, 0, {0xa8483a, 0xe08a6a, 0x6a2620}, 2},
    {47, "Iron helm", "Keeps good ideas in and bugs out.", T_HELM, UNCOMMON, {.defense = 6}, {NEED_WORLD, 1}, 0, {0x9aa4b8, 0xe0e6f2, 0x565f74}, 0},
    {48, "Horned helm", "The horns are only for show. Mostly.", T_HELM, RARE, {.defense = 8, .power = 2}, {NEED_LEVEL, 9}, 200, {0xb08a3a, 0xf0d080, 0x6a4c14}, 3},
    {49, "Night hood", "Nobody sees you blink.", T_HOOD, RARE, {.crit = 8}, {NEED_LEVEL, 9}, 200, {0x3a2a6a, 0x7a5ad0, 0x201640}, 5},
    {51, "Crystal hat", "The gem on it hums when a loop never ends.", T_HAT, RARE, {.power = 3, .crit = 4}, {NEED_LEVEL, 9}, 200, {0x1f8a80, 0x6af0d8, 0x0f4a48}, 5},
    {50, "Crown of C", "For the one who solved all 60 challenges.", T_CROWN, LEGENDARY, {.hearts = 1, .power = 4, .xp = 10}, {NEED_BADGE, 9}, 0, {0xffd54a, 0xfff6c8, 0xb07a10}, 4},
    // ---------- shields ----------
    {55, "Wooden shield", "It has bite marks on it.", T_SHIELD, COMMON, {.defense = 5}, {0}, 0, {0x8a5a2b, 0xc9a56b, 0x5a3b1a}},
    {56, "Iron shield", "Solid as a constant.", T_SHIELD, UNCOMMON, {.defense = 9}, {NEED_LEVEL, 5}, 100, {0x8a93a8, 0xe0e6f2, 0x4a5268}},
    {57, "Crystal shield", "You can see through it. Bugs cannot bite through it.", T_SHIELD, RARE, {.defense = 12}, {NEED_WORLD, 2}, 0, {0x6fd3f0, 0xe0faff, 0x2a6a9a}},
    {58, "Sky shield", "As light as a cloud, as hard as recursion.", T_SHIELD, LEGENDARY, {.defense = 16, .hearts = 1}, {NEED_BOSS, 1}, 0, {0xffd54a, 0xfff6c8, 0x3d7fe0}},
    // ---------- accessories ----------
    {68, "Copper ring", "A little stronger, a little prouder.", T_CHARM, COMMON, {.power = 1}, {NEED_LEVEL, 2}, 40, {0xc87a3a, 0xf0b880, 0x7a4418}, 0},
    {65, "Scholar's glasses", "You see mistakes, and learn more from them.", T_CHARM, UNCOMMON, {.xp = 20}, {NEED_LEVEL, 2}, 60, {0x8fb0e8, 0xffffff, 0x3a4152}, 3},
    {60, "Lucky coin", "Finds its friends for you.", T_CHARM, UNCOMMON, {.coins = 25}, {NEED_CHEST, 11}, 0, {0xf5c542, 0xfff0a8, 0x9a6a10}, 1},
    {61, "Swift boots", "They already know the way.", T_CHARM, UNCOMMON, {.speed = 10}, {NEED_CHEST, 12}, 0, {0x4f9a4a, 0x9fe08a, 0x24542a}, 2},
    {62, "Crystal charm", "It shows you the weak spot.", T_CHARM, RARE, {.crit = 8}, {NEED_CHEST, 21}, 0, {0x6fd3f0, 0xe0faff, 0x2a6a9a}, 4},
    {63, "Heart amulet", "It beats when you are in danger.", T_CHARM, RARE, {.hearts = 1}, {NEED_CHEST, 31}, 0, {0xff5a6e, 0xffc0c8, 0x8a1f30}, 5},
    {64, "Ember ring", "A spark of the magma, safe in gold.", T_CHARM, EPIC, {.power = 5}, {NEED_CHEST, 41}, 0, {0xff7a2a, 0xffe08a, 0x9a6a10}, 0},
    {66, "Cloud feather", "Your ability is ready much sooner.", T_CHARM, EPIC, {.cool = 30, .speed = 4}, {NEED_CHEST, 51}, 0, {0xe8f0ff, 0xffffff, 0x8aa4d0}, 6},
    {67, "Golden chip", "The heart of a very old computer.", T_CHARM, LEGENDARY, {.power = 3, .defense = 5, .crit = 5}, {NEED_CHEST, 52}, 0, {0xffd54a, 0xfff6c8, 0x3b2f10}, 7},
    {69, "Compiler heart", "A splinter of the Great Compiler, still warm.", T_CHARM, LEGENDARY, {.power = 6, .crit = 6, .haste = 10}, {NEED_CORE, 5}, 0, {0x4cd08a, 0xd8ffe8, 0x14503a}, 7},
    // ---------- consumables (what they do is in hero.c) ----------
    {HEALTH_POTION, "Health potion", "Gives back one heart.", T_USE, COMMON, {0}, {0}, 15, {0xff5a6e, 0xffc0c8, 0x8a1f30}, 8},
    {GRAND_POTION, "Grand potion", "Gives back all your hearts.", T_USE, RARE, {0}, {NEED_LEVEL, 5}, 35, {0xff7ad9, 0xffd8f4, 0x8a2070}, 8},
    {HINT_SCROLL, "Hint scroll", "Pays for a stronger hint, so it costs no heart. Used by itself in a challenge.", T_USE, UNCOMMON, {0}, {0}, 20, {0xe8d5a8, 0xfff8e0, 0x9a7a40}, 9},
    {STONE_SKIN, "Stone skin", "The next bite does nothing.", T_USE, UNCOMMON, {0}, {NEED_LEVEL, 3}, 25, {0x9aa4b8, 0xe0e6f2, 0x4a5268}, 8},
    {FROST_FLASK, "Frost flask", "All bugs stand still for 6 seconds.", T_USE, RARE, {0}, {NEED_LEVEL, 4}, 30, {0x6fd3f0, 0xe0faff, 0x2a6a9a}, 8},
};
const int GEAR_COUNT = sizeof GEAR / sizeof GEAR[0];

// Wizard colors: hat, brim, robe, sleeves, robe shade, trim, face, hat light, back
// The others: hair or helmet, its shade, outfit, outfit light, outfit shade, trim, face, second color, legs
#define FREE {0}, 0
const Skin HERO_SKINS[CLASSES][SKINS] = {
    [WIZARD] = {
        {"Violet", FREE, {0x6d28b8, 0x4a1a85, 0x5b2398, 0x8a45d0, 0x3d1670, 0xf5a623, 0x241347, 0xa35de0, 0x2d1659}},
        {"Forest", {NEED_LEVEL, 5}, 100, {0x2a7a48, 0x1a5030, 0x246a3e, 0x4fae6a, 0x164a2a, 0xe8d05a, 0x10281c, 0x6ad08a, 0x123a22}},
        {"Ember", {NEED_BADGE, 5}, 0, {0xb83a28, 0x7a2018, 0x9a2e20, 0xe06a40, 0x5a1610, 0xffd54a, 0x2c0f0c, 0xf08a5a, 0x4a120c}},
        {"Golden", {NEED_BADGE, 8}, 0, {0xf0b429, 0xa8720f, 0xe0a420, 0xffd86a, 0x8a5a0a, 0xffffff, 0x33240a, 0xffe9a0, 0x7a500a}} },
    [WARRIOR] = {
        {"Redwood", FREE, {0x8a4a20, 0x5a2c10, 0x9a4a3a, 0xc87a5a, 0x5a2a22, 0xf5a623, 0xf0bd90, 0xd04a3a, 0x4a3426}},
        {"Northern", {NEED_LEVEL, 5}, 100, {0xe8c860, 0xa88428, 0x3a5a8a, 0x7aa0d8, 0x20345a, 0xd5dbe8, 0xf6d0b0, 0x3d7fe0, 0x33405a}},
        {"Jungle", {NEED_BADGE, 7}, 0, {0x1f1a18, 0x0f0c0a, 0x3a7a3a, 0x7ac060, 0x1f4a22, 0xffd54a, 0xa86a40, 0x4cd08a, 0x3a2c1c}},
        {"Golden", {NEED_BADGE, 8}, 0, {0xf0b429, 0xa8720f, 0xe0a420, 0xffe08a, 0x8a5a0a, 0xffffff, 0xe0a878, 0xffd54a, 0x7a500a}} },
    [ARCHER] = {
        {"Woodland", FREE, {0x3a8a42, 0x225a2a, 0x8a5a2b, 0xb98a50, 0x5a3b1a, 0xf5c542, 0xf0c49a, 0xb0602a, 0x3a4a2a}},
        {"Autumn", {NEED_LEVEL, 5}, 100, {0xd07a28, 0x8a4a14, 0x6a4a2a, 0xa07a4a, 0x3f2a16, 0xffe08a, 0xc88a5a, 0x2a1c14, 0x4a3420}},
        {"Snow", {NEED_BADGE, 1}, 0, {0xd8e4f4, 0x8fa4c4, 0x5a7aa8, 0x9fc0e8, 0x34507a, 0x6fd3f0, 0xf8dcc8, 0xf0f0f0, 0x3a4a68}},
        {"Golden", {NEED_BADGE, 8}, 0, {0xf0b429, 0xa8720f, 0xe0a420, 0xffe08a, 0x8a5a0a, 0xffffff, 0xf0c49a, 0x6a3a10, 0x7a500a}} },
    [ASSASSIN] = {
        {"Midnight", FREE, {0x34304a, 0x1e1a30, 0x2c2840, 0x565074, 0x181426, 0xff4d5e, 0x3a2c3a, 0xb02a3c, 0x201c30}},
        {"Swamp", {NEED_LEVEL, 5}, 100, {0x3f5a34, 0x22341c, 0x32482a, 0x6a8a50, 0x1a2816, 0xb8ff5a, 0x24301c, 0x7a9a2a, 0x202c1a}},
        {"Ghost", {NEED_BADGE, 4}, 0, {0xc8d0e4, 0x8088a4, 0xa8b0c8, 0xe8ecf8, 0x60688a, 0x5ad1ff, 0x20283c, 0x7fa8e0, 0x707898}},
        {"Golden", {NEED_BADGE, 8}, 0, {0xf0b429, 0xa8720f, 0xe0a420, 0xffe08a, 0x8a5a0a, 0xffffff, 0x33240a, 0xffd54a, 0x7a500a}} },
    [KNIGHT] = {
        {"Steel", FREE, {0x9aa4b8, 0x626c82, 0x8a93a8, 0xc8d0e0, 0x4a5268, 0x3d7fe0, 0x141824, 0xe6ecf7, 0x565f74}},
        {"Crimson", {NEED_LEVEL, 5}, 100, {0xa83a3a, 0x6a2020, 0x9a3434, 0xe07a6a, 0x501616, 0xffd54a, 0x1c0a0a, 0xf0a090, 0x6a2424}},
        {"Obsidian", {NEED_BADGE, 6}, 0, {0x3a3a4a, 0x20202c, 0x32323f, 0x6a6a84, 0x16161e, 0xb84dff, 0x0a0a10, 0x8a8aa8, 0x24242e}},
        {"Golden", {NEED_BADGE, 8}, 0, {0xf0b429, 0xa8720f, 0xe0a420, 0xffe08a, 0x8a5a0a, 0xd9434f, 0x33240a, 0xfff0b8, 0x7a500a}} },
};
