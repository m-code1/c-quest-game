// The 20 C topics, one for each terminal: a short lesson, an example, and what knowing it does for your hero.
// Below them: the practice tasks, used for training, in the forge and against the guardians.
//   $a $b $c $d  random numbers between .lo and .hi    $w $v  two different random words    $=  the answer (only in the explanation)
// The answer of a "read the code" task is worked out by running it, so leave it NULL
#include "game.h"
#include <stddef.h>
#define WRITE .kind = WRITE_CODE
#define BUG(n) .kind = FIND_BUG, .line = n

const char *WORDS[] = {"tiger", "apple", "robot", "storm", "candle", "planet", "wizard", "stone", "forest", "dragon", "lamp", "bridge"};
const int WORD_COUNT = sizeof WORDS / sizeof WORDS[0];

// name, lesson, example, what it does per rank
const Topic TOPICS[TOPIC_COUNT] = {
    // ---------- World 1 ----------
    {"Printing", "printf shows text on the screen. Text goes in double quotes. %d marks the place for a whole number, and the number follows after a comma. \\n starts a new line.",
     "int gold = 7;\nprintf(\"Gold: %d\\n\", gold);\nprintf(\"Twice: %d\", gold * 2);", {.power = 1}},
    {"Variables", "A variable is a box with a name. Write its type, its name and a first value. int holds whole numbers, double holds decimals. = puts a new value in the box.",
     "int hp = 10;\nhp = hp - 3;\ndouble speed = 1.5;\nprintf(\"%d %.1f\", hp, speed);", {.coins = 3}},
    {"for loops", "A for loop repeats. It has three parts: where to start, how long to go on, and what to do after each round.",
     "for (int i = 0; i < 4; i++) {\n  printf(\"%d \", i);\n}", {.haste = 2}},
    {"if and else", "if runs a line only when its test is true, and else runs when it is not. == asks if two values are equal. A single = stores a value!",
     "int hp = 2;\nif (hp == 0) printf(\"Game over\");\nelse if (hp < 3) printf(\"Careful!\");\nelse printf(\"Fine\");", {.crit = 1}},
    // ---------- World 2 ----------
    {"Arrays", "An array keeps many values under one name. Counting starts at 0, so int a[3] has a[0], a[1] and a[2]. There is no a[3].",
     "int a[3] = {5, 8, 2};\na[1] = 9;\nfor (int i = 0; i < 3; i++)\n  printf(\"%d \", a[i]);", {.power = 1}},
    {"Functions", "A function is a small program with a name. It takes values in round brackets, and return hands a result back to the place that called it.",
     "int add(int a, int b) {\n  return a + b;\n}\nprintf(\"%d\", add(2, 5));", {.cool = 3}},
    {"while loops", "while repeats as long as its test is true. Something inside must change, or it never stops. Never put a ; right after the test.",
     "int n = 20;\nwhile (n > 5) {\n  n = n - 6;\n  printf(\"%d \", n);\n}", {.haste = 2}},
    {"Text", "Text is an array of letters with a hidden 0 at the end. s[0] is the first letter. One letter uses ' ' and %c, a whole text uses \" \" and %s.",
     "char s[] = \"bat\";\ns[0] = 'c';\nprintf(\"%s %c\", s, s[2]);", {.xp = 3}},
    // ---------- World 3 ----------
    {"Pointers", "A pointer holds the address of another variable. &x is the address of x. *p is the value at that address, so *p = 9 changes x.",
     "int x = 5;\nint *p = &x;\n*p = 9;\nprintf(\"%d\", x);", {.range = 6}},
    {"Division", "Between whole numbers, / drops everything after the point. % gives what is left over. Make one side a double to keep the decimals.",
     "printf(\"%d \", 17 / 5);\nprintf(\"%d \", 17 % 5);\nprintf(\"%.1f\", 17 / 5.0);", {.power = 1}},
    {"break, continue", "break leaves the loop at once. continue skips the rest of this round and goes on with the next one.",
     "for (int i = 1; i < 9; i++) {\n  if (i == 2) continue;\n  if (i == 5) break;\n  printf(\"%d \", i);\n}", {.defense = 1}},
    {"strlen", "strlen counts the letters of a text, without the hidden 0. The last letter is at strlen(s) - 1, because counting starts at 0.",
     "char s[] = \"code\";\nint n = strlen(s);\nprintf(\"%d %c\", n, s[n - 1]);", {.crit = 1}},
    // ---------- World 4 ----------
    {"switch", "switch jumps to the case with the same value. Without break, C goes on into the next case. default is for everything else.",
     "int d = 2;\nswitch (d) {\n  case 1: printf(\"one\"); break;\n  case 2: printf(\"two\"); break;\n  default: printf(\"many\");\n}", {.defense = 1}},
    {"scanf", "scanf reads what the user types. It needs the address of the variable, so write & in front. %d reads a whole number, %lf reads a double.",
     "int n;   /* the user types 6 */\nscanf(\"%d\", &n);\nprintf(\"%d\", n * n);", {.speed = 1}, "6"},
    {"do while", "do ... while tests at the end, so its body always runs at least once. Remember the ; after the test.",
     "int n = 9;\ndo {\n  printf(\"%d \", n);\n  n++;\n} while (n < 5);", {.haste = 2}},
    {"The ? : choice", "test ? a : b is a short if that gives a value: a when the test is true, and b when it is not.",
     "int hp = 3;\nchar *s = hp > 0 ? \"alive\" : \"lost\";\nprintf(\"%s\", s);", {.crit = 1}},
    // ---------- World 5 ----------
    {"Structs", "A struct groups values that belong together. Use a dot to reach a part, like h.hp. With a pointer to a struct, use an arrow: p->hp.",
     "struct Hero { int hp; int gold; };\nstruct Hero h = {10, 50}, *p = &h;\np->gold = 99;\nprintf(\"%d %d\", h.hp, h.gold);", {.power = 2}},
    {"malloc and free", "malloc gives you memory while the program runs. Ask for count * sizeof(type) bytes. When you are done, hand it back with free.",
     "int *a = malloc(3 * sizeof(int));\na[0] = 4; a[2] = 6;\nprintf(\"%d\", a[0] + a[2]);\nfree(a);", {.defense = 1}},
    {"Tables", "An array of arrays is a table. In g[row][column] both count from 0. A loop inside a loop visits every place.",
     "int g[2][2] = {{1, 2}, {3, 4}};\nfor (int r = 0; r < 2; r++)\n  for (int c = 0; c < 2; c++)\n    printf(\"%d \", g[r][c]);", {.power = 1}},
    {"Recursion", "A function may call itself with a smaller problem. It needs a case where it stops, or it never ends.",
     "int sum(int n) {\n  if (n == 0) return 0;\n  return n + sum(n - 1);\n}\nprintf(\"%d\", sum(4));", {.power = 2}},
};

// topic, title, code, prompt, answer, free hint, stronger hint, explanation. Three per topic: read, write, find the bug
const Task TASKS[] = {
    {0, "A sum in words", "printf(\"%d + %d = \", $a, $b);\nprintf(\"%d\", $a + $b);", "Type exactly what is printed.", NULL,
     "Each %d takes the next value after the comma.", "The first line prints the two numbers with a + between them, then the = sign.", "It prints $=: every %d is replaced by its value, and the rest is printed as it is.", .lo = {2, 2}, .hi = {9, 9}},
    {0, "Show the gold", "int gold = $a;\n______", "Print the word Gold, a colon, a space and the number, like Gold: $a", "printf(\"Gold: %d\", gold);",
     "Use printf with %d, and give it the variable after a comma.", "It looks like printf(\"Text: %d\", name); with your own text and name.", "%d is replaced by the value of gold, so it is right for every amount.",
     WRITE, .lo = {10, 100}, .hi = {99, 999}, .tests = {{"gold = $a", "gold = $b"}}},
    {0, "The wrong sign", "int hp = $a;\nprintf(\"HP: %c\", hp);", "It should print HP: $a. Type the broken line, fixed.", "printf(\"HP: %d\", hp);",
     "%c prints one letter. What prints a whole number?", "Whole numbers use %d.", "%c turns the number into a letter. %d prints it as a whole number.",
     BUG(2), .lo = {35, 40}, .hi = {99, 90}, .tests = {{"hp = $a", "hp = $b"}}},

    {1, "Copy and change", "int x = $a;\nint y = x + $b;\nx = $c;\nprintf(\"%d %d\", x, y);", "Type the two numbers that are printed.", NULL,
     "y was worked out before x changed.", "Go line by line, and write down what is in x and in y.", "It prints $=: y keeps the value it got on line 2, even when x changes later.", .lo = {2, 2, 50}, .hi = {20, 9, 99}},
    {1, "Pay the smith", "int gold = $a;\n______\nprintf(\"%d\", gold);", "Take $b away from gold.", "gold = gold - $b;",
     "Store a new value in gold with =.", "The right side is worked out first: gold minus $b.", "gold - $b is worked out first, and = stores the result in gold again. gold -= $b; does the same.",
     WRITE, .lo = {40, 5, 60}, .hi = {59, 30, 99}, .also = {"gold -= $b;"}, .tests = {{"gold = $a", "gold = $c"}}},
    {1, "Lost decimals", "int speed = $a.5;\nprintf(\"%.1f\", speed);", "It should print $a.5. Type the broken line, fixed.", "double speed = $a.5;",
     "Which type can hold a number with a point?", "int cuts off the .5, but double keeps it.", "int holds only whole numbers. double keeps the decimals.",
     BUG(1), .lo = {1}, .hi = {9}},

    {2, "Round and round", "int sum = 0;\nfor (int i = 1; i <= $a; i++) {\n  sum += $b;\n}\nprintf(\"%d\", sum);", "Type the number that is printed.", NULL,
     "How many rounds does the loop make?", "It makes $a rounds, and every round adds $b.", "It prints $=: the loop runs $a times and adds $b each time.", .lo = {3, 2}, .hi = {6, 9}},
    {2, "Count down", "for (______) {\n  printf(\"%d \", i);\n}", "Count down from $a to 1.", "int i = $a; i > 0; i--",
     "Three parts with ; between them: start, test, step.", "Start at $a, go on while i > 0, and use i-- as the step.", "The loop starts at $a, goes on while i is more than 0, and i-- takes 1 away after each round.",
     WRITE, .lo = {3}, .hi = {8}, .also = {"int i = $a; i >= 1; i--"}},
    {2, "Never ends", "int sum = 0;\nfor (int i = $a; i <= $b; i--) {\n  sum += i;\n}\nprintf(\"%d\", sum);", "It should add up $a to $b. Type the broken line, fixed.", "for (int i = $a; i <= $b; i++) {",
     "Which way does i go?", "i must grow to reach $b.", "With i-- the test i <= $b stays true. i++ lets i grow until the loop ends.", BUG(2), .lo = {1, 5}, .hi = {3, 9}},

    {3, "How are you?", "int hp = $a;\nif (hp > 60) printf(\"strong\");\nelse if (hp > $b) printf(\"tired\");\nelse printf(\"weak\");", "Type the word that is printed.", NULL,
     "Go through the tests from top to bottom. The first true one wins.", "Is $a more than 60? If not, is it more than $b?", "It prints $=. Only the first test that is true counts, and the rest is skipped.", .lo = {5, 25}, .hi = {95, 40}},
    {3, "The gate", "int keys = $a;\nif (______) printf(\"open\");\nelse printf(\"locked\");", "The gate opens with exactly $b keys. Write the test.", "keys == $b",
     "Which two signs ask if two values are equal?", "Use == between keys and $b. A single = would store a value.", "== compares two values. The test is true only when keys is $b.",
     WRITE, .lo = {1, 5}, .hi = {4, 9}, .tests = {{"keys = $a", "keys = $b"}, {"keys = $a", "keys = 20"}}},
    {3, "The shop", "int gold = $a;\nif (gold < $b) printf(\"buy\");\nelse printf(\"no\");", "A potion costs $b. With enough gold you buy it. Fix it.", "if (gold >= $b) printf(\"buy\");",
     "Look at the sign between gold and $b.", "You can buy with $b gold or more. Which sign means more or the same?", ">= is true for more or exactly enough. < is true only for people who cannot pay.",
     BUG(2), .lo = {50, 20}, .hi = {90, 40}, .tests = {{"gold = $a", "gold = $b"}, {"gold = $a", "gold = 3"}}},

    {4, "Two boxes", "int a[4] = {$a, $b, $c, $d};\nprintf(\"%d\", a[1] + a[3]);", "Type the number that is printed.", NULL,
     "Counting starts at 0. Which number is a[1]?", "a[1] is the second number and a[3] is the last one.", "It prints $=: a[1] is $b and a[3] is $d, because the first one is a[0].", .lo = {1, 2, 3, 4}, .hi = {20, 20, 20, 20}},
    {4, "The last one", "int hp[3] = {$a, $b, $c};\n______\nprintf(\"%d\", hp[0] + hp[1] + hp[2]);", "Set the last number in hp to 0.", "hp[2] = 0;",
     "There are 3 numbers, and counting starts at 0.", "The last one of 3 is hp[2].", "hp[0], hp[1], hp[2]: the last of three has number 2.", WRITE, .lo = {10, 30, 50}, .hi = {29, 49, 99}},
    {4, "Find the biggest", "int a[4] = {$a, $b, $c, $d}, big = a[0];\nfor (int i = 1; i < 4; i++) {\n  if (a[i] < big) big = a[i];\n}\nprintf(\"%d\", big);", "It should print the biggest. Type the broken line, fixed.", "if (a[i] > big) big = a[i];",
     "When should big get a new value?", "Only when a[i] is more than big.", "With < it keeps the smallest number. > keeps the biggest one.",
     BUG(3), .lo = {10, 30, 5, 20}, .hi = {29, 90, 60, 80}, .tests = {{"{$a, ", "{99, "}, {"$c, $d}", "3, 98}"}}},

    {5, "A small machine", "int f(int n) {\n  return n * $a + $b;\n}\nprintf(\"%d\", f($c));", "Type the number that is printed.", NULL,
     "Put $c in the place of n.", "Work out $c * $a first, then add $b.", "It prints $=: n is $c, so f gives back $c * $a + $b.", .lo = {2, 1, 3}, .hi = {5, 9, 9}},
    {5, "Area", "int area(int w, int h) {\n  ______\n}\nprintf(\"%d\", area($a, $b));", "Give back the area: w times h.", "return w * h;",
     "Which word hands a result back?", "return, then the calculation, then a semicolon.", "return hands w * h back to the place that called the function.", WRITE, .lo = {2, 2, 11, 3}, .hi = {9, 9, 20, 8}, .tests = {{"area($a, $b)", "area($c, $d)"}}},
    {5, "Nothing comes back", "int bonus(int gold) {\n  gold + $a;\n}\nprintf(\"%d\", bonus($b));", "It should print $b plus $a. Type the broken line, fixed.", "return gold + $a;",
     "The sum is worked out, but then it is lost.", "Which word is missing in front of gold + $a?", "Without return the function works out the sum and throws it away.", BUG(2), .lo = {5, 10, 60}, .hi = {30, 50, 90}, .tests = {{"bonus($b)", "bonus($c)"}}},

    {6, "Count the steps", "int n = $a, steps = 0;\nwhile (n > 0) {\n  n = n - $b;\n  steps++;\n}\nprintf(\"%d\", steps);", "Type the number that is printed.", NULL,
     "Write down n after every round.", "Start at $a and take $b away until n is 0 or less.", "It prints $=: that is how often $b can be taken away before n is 0 or less.", .lo = {10, 3}, .hi = {25, 7}},
    {6, "Grow", "int n = 1;\nwhile (______) {\n  n = n * 2;\n}\nprintf(\"%d\", n);", "Double n for as long as it is less than $a.", "n < $a",
     "Only the test is missing.", "Compare n with $a.", "The loop goes on while n is less than $a, and stops as soon as it is not.", WRITE, .lo = {20}, .hi = {120}, .tests = {{"n = 1", "n = 3"}}},
    {6, "Wrong way", "int n = $a;\nwhile (n > 0) {\n  printf(\"%d \", n);\n  n++;\n}", "It should count down from $a to 1. Type the broken line, fixed.", "n--;",
     "The loop stops when n is 0. Does n get closer to 0?", "Take 1 away instead of adding 1.", "n++ makes n bigger, so n > 0 stays true. n-- brings it down to 0.", BUG(4), .lo = {3}, .hi = {8}, .also = {"n = n - 1;", "--n;"}},

    {7, "Two letters", "char s[] = \"$w\";\nprintf(\"%c%c\", s[0], s[2]);", "Type the letters that are printed.", NULL,
     "s[0] is the first letter.", "s[2] is the third letter, because counting starts at 0.", "It prints $=: letter 0 and letter 2 of the word."},
    {7, "Any word", "char name[] = \"$w\";\nprintf(\"Hi ______!\", name);", "Only the sign for a whole text is missing.", "%s",
     "%d is for whole numbers and %c for one letter.", "Text is also called a string. Which letter could that be?", "%s prints a whole text.", WRITE, .tests = {{"$w", "$v"}}},
    {7, "Quotes", "char s[] = \"$w\";\ns[0] = \"X\";\nprintf(\"%s\", s);", "Change the first letter to X. Type the broken line, fixed.", "s[0] = 'X';",
     "Look at the quotes. How do you write one letter?", "One letter goes between single quotes.", "\"X\" is a text, even if it has one letter. 'X' is a single letter, and that fits in s[0].", BUG(2)},

    {8, "From afar", "int gold = $a;\nint *p = &gold;\n*p = *p + $b;\nprintf(\"%d\", gold);", "Type the number that is printed.", NULL,
     "p holds the address of gold.", "*p is gold itself, so line 3 changes gold.", "It prints $=: *p is another name for gold, so gold grows by $b.", .lo = {10, 2}, .hi = {50, 30}},
    {8, "Heal", "void heal(int *hp) {\n  ______\n}\nint me = $a;\nheal(&me);\nprintf(\"%d\", me);", "Add $b to the number that hp points at.", "*hp = *hp + $b;",
     "hp is an address. How do you reach the number there?", "Put a * in front of hp, on both sides.", "*hp is the number itself. Without the * you would change the address.",
     WRITE, .lo = {10, 5, 50}, .hi = {40, 20, 90}, .also = {"*hp += $b;"}, .tests = {{"me = $a", "me = $c"}}},
    {8, "Point there", "int a = $a, b = $b;\nint *p = &a;\np = b;\nprintf(\"%d\", *p);", "p should point at b now. Type the broken line, fixed.", "p = &b;",
     "p needs an address, not a number.", "Which sign gives the address of a variable?", "&b is the address of b. b alone is only the number in it.", BUG(3), .lo = {1, 50}, .hi = {49, 99}},

    {9, "Share the coins", "int coins = $a;\nprintf(\"%d and %d\", coins / $b, coins % $b);", "Type exactly what is printed.", NULL,
     "/ gives whole shares, and % gives what is left.", "How often does $b fit into $a? And how much is left then?", "It prints $=: / drops the decimals, and % is the rest.", .lo = {17, 3}, .hi = {59, 9}},
    {9, "Seconds", "int secs = $a;\nprintf(\"%d min %d s\", secs / 60, ______);", "Write what is left after the full minutes.", "secs % 60",
     "Which sign gives the rest of a division?", "Use % with 60.", "secs / 60 gives the full minutes, and secs % 60 the seconds that are left.", WRITE, .lo = {61, 200}, .hi = {199, 599}, .tests = {{"secs = $a", "secs = $b"}}},
    {9, "Always 0 percent", "int got = $a, all = $b;\nprintf(\"%d%%\", got / all * 100);", "It prints 0%. Print the real percentage, without decimals.", "printf(\"%d%%\", got * 100 / all);",
     "got / all is worked out first, and it is less than 1.", "Multiply by 100 first, then divide.", "$a / $b is 0 for whole numbers. With got * 100 first, nothing gets lost.", BUG(2), .lo = {3, 12}, .hi = {11, 40}, .tests = {{"got = $a", "got = 2"}}},

    {10, "Skip and stop", "for (int i = 1; i < 10; i++) {\n  if (i % $a == 0) continue;\n  if (i > $b) break;\n  printf(\"%d\", i);\n}", "Type exactly what is printed.", NULL,
     "continue skips one number. break ends everything.", "Leave out every number that can be divided by $a, and stop after $b.", "It prints $=: the multiples of $a are skipped, and the loop ends when i is more than $b.", .lo = {2, 4}, .hi = {3, 8}},
    {10, "Enough", "for (int i = 1; i < 50; i++) {\n  if (i * i > $a) ______\n  printf(\"%d \", i);\n}", "End the loop when i * i is more than $a.", "break;",
     "Which word leaves a loop at once?", "It is one word and a semicolon.", "break leaves the loop at once, so nothing more is printed.", WRITE, .lo = {10}, .hi = {60}},
    {10, "Skip only one", "for (int i = 1; i <= $a; i++) {\n  if (i == $b) break;\n  printf(\"%d\", i);\n}", "It should skip only $b and print the rest. Fix the line.", "if (i == $b) continue;",
     "break ends the whole loop.", "Which word skips only this round?", "continue jumps to the next round, and break ends the loop.", BUG(2), .lo = {6, 2}, .hi = {9, 5}},

    {11, "Together", "char a[] = \"$w\", b[] = \"$v\";\nint n = strlen(a) + strlen(b);\nprintf(\"%d\", n);", "Type the number that is printed.", NULL,
     "strlen counts the letters of a word.", "Count both words and add them up. The hidden 0 does not count.", "It prints $=: that is how many letters $w and $v have together."},
    {11, "Every letter", "char s[] = \"$w\";\nfor (int i = 0; ______; i++) {\n  printf(\"%c-\", s[i]);\n}", "Write the test, so it works for any word.", "i < strlen(s)",
     "How many letters are there? Let C count them.", "Go on while i is less than strlen(s).", "The letters have the numbers 0 to strlen(s) - 1, so i must stay less than strlen(s).", WRITE, .also = {"i < (int)strlen(s)", "s[i]"}, .tests = {{"$w", "$v"}, {"$w", "ox"}}},
    {11, "Backwards", "char s[] = \"$w\";\nfor (int i = strlen(s) - 1; i > 0; i--) {\n  printf(\"%c\", s[i]);\n}", "The first letter of the word is missing. Fix the line.", "for (int i = strlen(s) - 1; i >= 0; i--) {",
     "What is the number of the first letter?", "The first letter has the number 0. Does i ever get there?", "The letters have the numbers strlen(s) - 1 down to 0, so the loop must still run when i is 0.", BUG(2), .also = {"for (int i = strlen(s) - 1; i > -1; i--) {"}, .tests = {{"$w", "$v"}}},

    {12, "Which lamp?", "int n = $a;\nswitch (n % 3) {\n  case 0: printf(\"red\"); break;\n  case 1: printf(\"green\");\n  default: printf(\"blue\");\n}", "Type exactly what is printed.", NULL,
     "What is $a % 3? Then look for a missing break.", "Case 1 has no break, so C goes on into the next line.", "It prints $=. Without break, C goes on into the next case.", .lo = {4}, .hi = {20}},
    {12, "Block!", "int key = $a;\nswitch (key) {\n  case 1: printf(\"Attack\"); break;\n  ______ printf(\"Block\"); break;\n  default: printf(\"Wait\");\n}", "Block when key is $a.", "case $a:",
     "It looks like the line above it.", "The word case, the number, and a colon.", "case $a: is the place where switch jumps to when key is $a.", WRITE, .lo = {2}, .hi = {9}, .tests = {{"key = $a", "key = 0"}, {"key = $a", "key = 1"}}},
    {12, "Two names", "int level = $a;\nswitch (level) {\n  case $a: printf(\"Hero\");\n  default: printf(\"Rookie\");\n}", "It should print only Hero. Type the broken line, fixed.", "case $a: printf(\"Hero\"); break;",
     "After Hero, C goes on into the next line.", "Which word ends a case?", "break leaves the switch. Without it, C goes on into default.", BUG(3), .lo = {2}, .hi = {20}, .tests = {{"level = $a", "level = 1"}}},

    {13, "Two answers", "int a, b;   /* the user types $a $b */\nscanf(\"%d %d\", &a, &b);\nprintf(\"%d\", a * b);", "Type the number that is printed.", NULL,
     "a gets the first number and b the second.", "Multiply $a by $b.", "It prints $=: scanf stores $a in a and $b in b.", .lo = {2, 2}, .hi = {9, 9}, .input = "$a $b"},
    {13, "Ask twice", "int w, h;\n______\nprintf(\"%d\", w * h);", "Read two whole numbers: first w, then h.", "scanf(\"%d %d\", &w, &h);",
     "One scanf can read both: use %d two times.", "Give it the addresses: &w and &h.", "scanf stores what the user types at the addresses of w and h.", WRITE, .lo = {2, 2}, .hi = {9, 9}, .input = "$a $b", .tests = {{NULL, "3 11"}}},
    {13, "Where to put it", "int n;\nscanf(\"%d\", n);\nprintf(\"%d\", n + $a);", "scanf cannot find n. Type the broken line, fixed.", "scanf(\"%d\", &n);",
     "scanf needs to know where n is.", "Which sign gives the address of a variable?", "&n is the address of n, so scanf knows where to store the number.", BUG(2), .lo = {5, 2}, .hi = {30, 40}, .input = "$b"},

    {14, "At least once", "int n = $a, k = 0;\ndo {\n  n = n - $b;\n  k++;\n} while (n > 0);\nprintf(\"%d\", k);", "Type the number that is printed.", NULL,
     "The body runs before the first test.", "Take $b away again and again. How often until n is 0 or less?", "It prints $=: the test comes after the body, so there is always a first round.", .lo = {1, 4}, .hi = {20, 9}},
    {14, "Down to one", "int n = $a;\ndo {\n  printf(\"%d \", n);\n  n--;\n} while (______);", "Count down and stop after 1.", "n > 0",
     "After printing 1, n becomes 0.", "Go on while n is more than 0.", "When 1 was printed, n-- makes it 0, and the test n > 0 ends the loop.", WRITE, .lo = {3, 6}, .hi = {5, 9}, .tests = {{"n = $a", "n = $b"}}},
    {14, "Only one hit", "int hp = $a, hits = 0;\ndo {\n  hp = hp - $b;\n  hits++;\n} while (hp < 0);\nprintf(\"%d\", hits);", "Hit until hp is 0 or less. Type the broken line, fixed.", "} while (hp > 0);",
     "When should the loop go on?", "Go on while there is hp left.", "The test says when to go on, not when to stop: while hp is more than 0.", BUG(5), .lo = {30, 4}, .hi = {60, 9}, .tests = {{"hp = $a", "hp = 9"}}},

    {15, "The distance", "int a = $a, b = $b;\nint x = a < b ? b - a : a - b;\nprintf(\"%d\", x);", "Type the number that is printed.", NULL,
     "Is $a less than $b?", "If yes, take b - a. If not, take a - b.", "It prints $=: the choice makes sure that the smaller number is taken from the bigger one.", .lo = {1, 1}, .hi = {30, 30}},
    {15, "Even or odd", "int n = $a;\nprintf(\"%s\", ______);", "Give \"even\" or \"odd\" for any n, with ? and :", "n % 2 == 0 ? \"even\" : \"odd\"",
     "First the test, then ?, then both texts with : between them.", "The test for even is n % 2 == 0.", "n % 2 is 0 for even numbers. Then the first text is taken, otherwise the second.", WRITE, .lo = {10, 40}, .hi = {39, 90}, .also = {"n % 2 ? \"odd\" : \"even\""}, .tests = {{"n = $a", "n = 7"}, {"n = $a", "n = 8"}}},
    {15, "First aid", "int hp = $a;\nint heal = hp < 50 ? 0 : 20;\nprintf(\"%d\", heal);", "Heal 20, but only below 50 hp. Type the broken line, fixed.", "int heal = hp < 50 ? 20 : 0;",
     "What does it give when hp < 50 is true?", "The two values are the wrong way around.", "The value after ? is for true, and the value after : is for false.", BUG(2), .lo = {10}, .hi = {49}, .tests = {{"hp = $a", "hp = 80"}, {"hp = $a", "hp = 50"}}},

    {16, "Twins", "struct Hero { int hp; int mana; };\nstruct Hero a = {$a, $b}, b = a;\nb.hp = $c;\nprintf(\"%d %d\", a.hp, b.mana);", "Type the two numbers that are printed.", NULL,
     "b = a makes a copy.", "Changing b.hp does not change a.hp.", "It prints $=: b is a copy, so a keeps its own hp.", .lo = {10, 1, 50}, .hi = {49, 30, 99}},
    {16, "Take a hit", "struct Hero { int hp; int mana; };\nvoid hit(struct Hero *h) {\n  ______\n}\nstruct Hero me = {$a, 5};\nhit(&me);\nprintf(\"%d\", me.hp);", "Take $b from the hp of the hero that h points at.", "h->hp = h->hp - $b;",
     "h is a pointer, so a dot does not work.", "Use an arrow: h->hp.", "h->hp is the hp of the hero that h points at.", WRITE, .lo = {30, 3, 60}, .hi = {50, 20, 90}, .also = {"h->hp -= $b;"}, .tests = {{"{$a, 5}", "{$c, 5}"}}},
    {16, "Whose price?", "struct Item { int price; int count; };\nstruct Item it = {$a, $b};\nprintf(\"%d\", price * count);", "It does not know price. Type the broken line, fixed.", "printf(\"%d\", it.price * it.count);",
     "price is a part of it.", "Use a dot: it.price.", "The parts of a struct belong to a variable, so C needs to know which one: it.price.", BUG(3), .lo = {2, 2}, .hi = {15, 9}, .tests = {{"{$a, ", "{20, "}}},

    {17, "Own memory", "int *a = malloc($a * sizeof(int));\nfor (int i = 0; i < $a; i++) a[i] = i * $b;\nprintf(\"%d\", a[$c]);\nfree(a);", "Type the number that is printed.", NULL,
     "What does the loop store in a[$c]?", "a[i] is i * $b. Put $c in the place of i.", "It prints $=: a[$c] holds $c * $b.", .lo = {4, 3, 1}, .hi = {6, 9, 3}},
    {17, "Ask for room", "int n = $a;\n______\nfor (int i = 0; i < n; i++) a[i] = i;\nprintf(\"%d\", a[n - 1]);\nfree(a);", "Make room for n whole numbers. Call it a.", "int *a = malloc(n * sizeof(int));",
     "a is a pointer, and malloc gives it memory.", "Ask for n * sizeof(int) bytes.", "malloc counts in bytes, so n numbers need n * sizeof(int).", WRITE, .lo = {3, 10}, .hi = {9, 20}, .tests = {{"n = $a", "n = $b"}}},
    {17, "Give it back", "int *a = malloc(3 * sizeof(int));\na[0] = $a;\nprintf(\"%d\", a[0]);\nfree(*a);", "free gets the wrong thing. Type the broken line, fixed.", "free(a);",
     "free needs the address that malloc gave you.", "*a is a number. The address is a.", "free wants the pointer from malloc. *a is only the first number in that memory.", BUG(4), .lo = {2}, .hi = {99}},

    {18, "Row and column", "int g[2][3] = {{$a, $b, $c}, {$d, 5, 6}};\nprintf(\"%d\", g[0][2] + g[1][0]);", "Type the number that is printed.", NULL,
     "First the row, then the column. Both count from 0.", "g[0][2] is the last one of the first row.", "It prints $=: g[0][2] is $c and g[1][0] is $d.", .lo = {1, 1, 7, 11}, .hi = {6, 6, 20, 30}},
    {18, "The last column", "int g[2][3] = {{1, 2, $a}, {3, 4, $b}}, sum = 0;\nfor (int r = 0; r < 2; r++) {\n  sum += ______;\n}\nprintf(\"%d\", sum);", "Add up the last column.", "g[r][2]",
     "r is the row. Which number has the last of 3 columns?", "Columns are 0, 1 and 2.", "g[r][2] is the last number of row r.", WRITE, .lo = {5, 5}, .hi = {30, 30}},
    {18, "A row is missing", "int g[3][2] = {{1, 2}, {3, 4}, {5, $a}}, sum = 0;\nfor (int r = 0; r < 2; r++) {\n  for (int c = 0; c < 2; c++) sum += g[r][c];\n}\nprintf(\"%d\", sum);", "It should add up all numbers. Type the broken line, fixed.", "for (int r = 0; r < 3; r++) {",
     "How many rows does g have?", "There are 3 rows: 0, 1 and 2.", "g[3][2] has 3 rows, so r must go up to 2.", BUG(2), .lo = {6}, .hi = {50}},

    {19, "Down the stairs", "int f(int n) {\n  if (n == 0) return $a;\n  return f(n - 1) + $b;\n}\nprintf(\"%d\", f($c));", "Type the number that is printed.", NULL,
     "f(0) is $a. What is f(1)?", "Every step up adds $b, and there are $c steps.", "It prints $=: $a at the bottom, and $b more for each of the $c steps.", .lo = {1, 2, 2}, .hi = {9, 6, 5}},
    {19, "Powers of two", "int power(int n) {\n  if (n == 0) return 1;\n  return ______;\n}\nprintf(\"%d\", power($a));", "power(n) is 2 * 2 * 2 ... with n twos.", "2 * power(n - 1)",
     "Use the answer for a smaller n.", "power(n) is 2 times power(n - 1).", "One 2 times the power of the rest. power(0) ends it.", WRITE, .lo = {3, 6}, .hi = {5, 9}, .also = {"power(n - 1) * 2"}, .tests = {{"power($a)", "power($b)"}, {"power($a)", "power(1)"}}},
    {19, "Count the digits", "int digits(int n) {\n  if (n < 10) return 0;\n  return 1 + digits(n / 10);\n}\nprintf(\"%d\", digits($a));", "It is always one too low. Type the broken line, fixed.", "if (n < 10) return 1;",
     "How many digits does the number 7 have?", "A number below 10 has one digit, not zero.", "The case that ends it counts too: a number below 10 has 1 digit.", BUG(2), .lo = {100}, .hi = {9999}, .tests = {{"digits($a)", "digits(7)"}, {"digits($a)", "digits(12345)"}}},
};
const int TASK_COUNT = sizeof TASKS / sizeof TASKS[0];
