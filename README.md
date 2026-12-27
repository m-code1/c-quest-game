# C Quest (raylib version)

A 2D pixel adventure that teaches basic C, written in C with raylib.
Explore five worlds, push crates, find keys and hidden passages, fight bugs, and program terminals to open the way.
There are 20 terminals with 3 challenges each: predict the output, write the code, and find the bug (60 in total).
The code you type is really run, in a safe little C interpreter inside the game, so any answer that works is right.
Play as a wizard, warrior, archer, assassin or knight. You earn experience, coins and equipment for solving challenges,
finishing worlds, finding treasure, beating bugs and getting achievements.
Knowing C is what makes you strong: every topic you learn gives a bonus, code upgrades your weapon in the forge, and the
shields of the five guardians only fall when you solve their program. Beat them all, wake the Great Compiler, finish the story.
Your progress, stars, gems, best scores, achievements, hero and items are saved.

## Gameplay
<p align="center">
  <img src="docs/gameplay.gif" width="640" alt="Short clip: the wizard solves a challenge, a gate opens, a bug is hit, and the knight fights the Segfault Dragon"><br>
  <em>Explore, solve a challenge to open the gate, then break a guardian's shield with code.</em>
</p>

<table>
  <tr>
    <td align="center" width="50%"><img src="docs/explore.png" alt="An archer shoots an arrow in Crystal Caves"><br><b>Explore</b><br>Five worlds with crates, levers, keys and bugs</td>
    <td align="center" width="50%"><img src="docs/challenge.png" alt="A find the bug challenge about pointers"><br><b>Solve</b><br>Read, write and repair real C code</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/guardian.png" alt="A knight fights the Infinite Looper"><br><b>Fight</b><br>Guardians whose shields only fall to code</td>
    <td align="center"><img src="docs/skills.png" alt="The C skills screen with 20 topics"><br><b>Learn</b><br>Every topic you learn makes your hero stronger</td>
  </tr>
  <tr>
    <td align="center" colspan="2"><img src="docs/heroes.png" width="50%" alt="The character screen with five classes"><br><b>Choose your hero</b><br>Five classes, each with its own weapons and ability</td>
  </tr>
</table>

## Build and run
You need a C compiler and raylib (5.x).

```
make              # builds ./cquest  (cquest.exe on Windows)
make run
```
If raylib is not installed in a standard place:
`make RAYLIB_PATH=C:/raylib/raylib` (the folder that contains `src/raylib.h` and `src/libraylib.a`).
In VS Code: Terminal > Run Build Task (Ctrl+Shift+B).

Tested on Linux. The Makefile also has Windows and macOS settings, but I could not test those here.

## Controls
- Move: arrow keys / WASD, or drag the on-screen joystick
- Attack: Space / F, or the Attack button
- Ability of your class: Q, or its button
- Use a potion or flask: E, or its button
- Your hero: "My hero" in the start menu or in the pause menu (profile, character, inventory, C skills, forge)
- The joystick and Attack button stay hidden until you touch the screen. T shows or hides them
- Menus: arrow keys and Enter, or click. Esc goes back
- Pause: P or Esc (or the blue button). R restarts the world with new questions, N goes to the next world
- In a quest box: type, Enter = check, Tab = hint, Esc = close
- On a touch screen a small keyboard with all C signs opens; tap the answer box to show or hide it

## How a world works
- Walk into things to use them: terminals, levers, signs, chests, doors, cracked walls. Push crates. Shoot a crate to put it back.
- A terminal asks up to 3 challenges. The first opens its gate. The second can switch on a machine (a bridge, security beams
  or a vault). The third fills your hearts.
- Some terminals have no power until you pull a lever, hold down plates with crates, or defeat the guards in a cave.
- The exit chest opens with all four keys. The bar at the top says what to do next.
- Stars: finish the world, make at most 2 mistakes, find all 3 gems. The clock stops while you read a question.
- Replaying a world picks challenges you have not solved yet first.

## C makes you strong
- **C skills**: 20 topics, one for each terminal, with a short lesson and an example. Each of the 3 challenges of a terminal is one rank,
  and each rank gives a bonus: more power, faster attacks, more defense and so on.
- **Practice**: endless new tasks for every topic you have reached, with new numbers each time. No hearts at stake, free hints.
  5 practice tasks on a topic with all 3 challenges solved give the last rank: mastered.
- **Level limit**: you start with a limit of level 5. Every 4 solved challenges raise it by one (20 with all 60), and every 4 mastered topics
  by one more (up to 25). Experience you earn above the limit is kept.
- **Forge**: make your weapon and armor better, up to +3. +1 takes one task, +2 two and +3 three in a row. You pay when the last one is right.
- **Guardians**: when a world is finished, its guardian wakes up (Worlds and guardians in the start menu, or B on the results).
  Weapons do nothing to its shield. Go to the terminal with light and solve the task: the shield falls, and for a moment every hit counts double.
  A guardian has 3 shields, the Null King has 5. If you run out of hearts, the shields you broke stay broken.
  Red floor is a warning: leave it before it flashes.
- Each guardian gives back a core with a bonus that stays, and the next part of the story. The Null King waits for the other four cores.

## Your hero
| Class | Uses | Ability (Q) |
|---|---|---|
| Wizard | wands, robes, hats | Star burst: eight shots in every direction |
| Warrior | swords, axes, heavy weapons, medium armor, helmets | Whirlwind: hits every bug next to you |
| Archer | bows, crossbow, light armor, hoods | Piercing arrow: double power, goes through every bug in its way |
| Assassin | daggers, light weapons, light armor, hoods | Shadow dash: three steps, critical hits on the way |
| Knight | swords, shields, heavy armor, helmets | Shield wall: nothing hurts you for 4 seconds |

- You can change class at any time. Each class remembers what it wears.
- Power is the damage of a hit, critical is the chance of double damage, defense is the chance that a bite does nothing.
  Every level gives 1 power; levels 8, 16 and 24 give a heart. Level 25 is the highest.
- Some items cost coins and need a level. Others are rewards: for a world, a treasure chest, an achievement or the big bug in Sky Citadel.
- A hint scroll pays for the stronger hint in a challenge, so it costs no heart. Consumables are used up.
- A save from before there were heroes is counted: you get the experience, coins and rewards for what you already did.

## Files (src/)
| File | What it does |
|---|---|
| `game.h` | all shared types and the function list |
| `data_levels.c` | **edit me**: maps, bugs, colors, dark rooms, signs, what each terminal needs and switches on |
| `data_quests.c` | **edit me**: every challenge, answer, hint and wrong-answer message (how-to at the top) |
| `data_sprites.c` | **edit me**: wizard and bug pixel art (letters = colors) |
| `data_heroes.c` | **edit me**: classes, skins, every item with its price and what it needs, who can use what |
| `data_hero_art.c` | **edit me**: pixel art of the other classes, helmets, shields and item pictures |
| `data_lessons.c` | **edit me**: the 20 topics (lesson, example, bonus) and the 60 patterns for practice tasks (how-to at the top) |
| `data_bosses.c` | **edit me**: the guardians: life, reward, arena map and pixel art |
| `learn.c` | ranks, level limit, practice and the forge. Costs and bonuses are at the top (**edit me**) |
| `boss.c` | the fights: shields, attacks, warnings on the floor, the card after a fight |
| `story.c` | **edit me**: the story, its pictures and the certificate at the end |
| `world.c` | background, terminals, gates, chest, torches, dust, dark rooms |
| `wizard.c` | the wizard, staff, orb and cast animation |
| `hero.h` | types and functions of the hero (part of `game.h`) |
| `hero.c` | hero rules: levels, coins, rewards, shop, wearing items, abilities. What you earn is at the top (**edit me**) |
| `hero_art.c` | draws the heroes, their weapons and the item pictures |
| `hero_menu.c` | the profile, character, inventory, C skills and forge screens |
| `bugs.c` | bug movement and drawing, the shots of every weapon, sparkles |
| `game.c` | loading worlds, moving, getting hurt, safe respawn spots |
| `objects.c` | puzzle objects: keys, doors, crates, plates, lever, bridge, beams, spikes, chests, signs, flags |
| `quest.c` | checks and explains answers, draws the quest box |
| `minic.c` | the safe C interpreter that runs the player's code |
| `keyboard.c` | on-screen keyboard for touch screens |
| `progress.c` | stars, score, achievements, rewards, and which challenge comes next |
| `touch.c` | notices when the screen is touched (Windows) |
| `font.c` | loads the fonts in `assets/fonts/` and draws text (`ui_text`, `ui_bold`, `ui_mono`) |
| `menu.c` | start menu, world selection, achievements, pause menu, results |
| `save.c` | saved progress |
| `sound.c` | **edit me**: sound effects, made from short lists of notes |
| `main.c` | window, game loop, HUD, touch controls |

Map legend: `#` wall, `.` floor, `P` start, `1-4` terminals, `a-d` gates (opened by terminal 1-4), `*` exit chest,
`k` brass key, `L` key door, `B` crate, `o` plate, `O` stone door, `v` lever, `~` water, `=` bridge, `|` beam, `A` vault,
`^` spikes, `%` cracked wall, `E` guard door, `C` chest, `g` gem (3 per world), `h` heart, `S` sign, `F` checkpoint.

## Fonts
Text uses the DejaVu fonts in `assets/fonts/` (free license, see `LICENSE-DejaVu.txt`).
Keep the `assets` folder next to `src` (run the game from the project folder) or next to the program.
To change a font, replace the `.ttf` file or the names in `fonts_load()` in `src/font.c`.
Text is drawn at the window's real resolution, so it stays sharp in any window size.
Moving text uses eased timing like GSAP; the speeds are in `center_letters()` in `src/font.c`.
If a font file is missing, the game falls back to raylib's small built-in font.

## Good to know
- Progress is kept in `cquest_save.txt` next to the program. Delete that file to start over.
- The game draws on an 800x440 virtual screen and scales it to any window size.
- Player code never touches your computer: `minic.c` reads it and plays it step by step in 64 KB of its own memory.
  It has no files, no network and no way to start programs, and it stops programs that never end.
- An answer is right if the finished program prints the same as with the model answer, also when values are changed (`.tests`).
- `.wrong` lists common mistakes with a message for each. Other mistakes get the compiler's or the program's own story.
- A small slip in a right answer (capitals, a missing `;`) is explained and costs no heart. The third miss shows the answer.
- New scoring ideas go into `on_event()` in `progress.c`; the game reports everything that happens there.
- Bugs can have more than one life (`hp`) and can be guards. The big bug in Sky Citadel uses both. The guardians are the first bug of their arena.
- New practice task: add a line to `TASKS` in `data_lessons.c`. `$a` to `$d` become numbers, `$w` and `$v` words; the answer of a
  "read the code" task is worked out by running the code.
- Android and web builds were not tested. The touch controls and keyboard were tested with a mouse.
- New item: add a line to `GEAR` in `data_heroes.c` with a new id (1 to 99). Never change or reuse an id: ids are in the save file.
  Price 0 means it is given as soon as its need is met. New skin: change a line in `HERO_SKINS`.
- The save file keeps its old lines. `name`, `hero`, `wears`, `items`, `treasure` and `stats` belong to the hero, `learn`, `trained`, `forged` and
  `guardians` to the C skills; a save from before them keeps its level. Damaged values are repaired.
- Dev options: `./cquest --level 4` skips the menu, starts in world 4 and unlocks it. `./cquest --fight 2` starts the fight with guardian 2.
- Using your own art later: Aseprite/Piskel sprite sheets can replace the letter grids with
  `LoadTexture` + `DrawTexturePro`.
