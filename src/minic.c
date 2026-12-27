// Runs the player's C code safely. Nothing is compiled and nothing outside this file is touched: the program
// lives in its own small block of memory, cannot open files or start anything, and is stopped if it never ends.
// Knows the C that the quests teach: numbers, char, arrays, strings, pointers, structs, functions, if, loops,
// switch, printf, scanf, strlen, malloc and so on. Every read and write is checked, so mistakes that real C
// lets pass silently (a[3] in an array of 3, a variable without a value) get a clear message.
#include "minic.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Jumping out when something is wrong with the program. On Windows the compiler's own version is used, because it needs
// no library (the C libraries of raylib's w64devkit and other compilers do not agree on setjmp)
#if defined(_WIN32) && defined(__GNUC__)
typedef void *Jump[8];
#define SET_JUMP(j) __builtin_setjmp(j)
#define JUMP(j) __builtin_longjmp(j, 1)
#else
#include <setjmp.h>
typedef jmp_buf Jump;
#define SET_JUMP(j) setjmp(j)
#define JUMP(j) longjmp(j, 1)
#endif

enum { MEM = 65536, GAP = 64, MAX_TOKENS = 700, MAX_NODES = 2500, MAX_TYPES = 200, MAX_VARS = 100, MAX_FUNCS = 12, SLOTS = 40, STEPS = 60000, DEPTH = 100 };

typedef struct Type Type;
typedef struct { char name[24]; Type *t; int at; } Field;
struct Type { char k; Type *to, *first; int n, size, nf; char tag[24]; Field f[8]; };      // first: an array used as a value is a pointer to its first item
// kinds: v void, c char, h short, i int, u unsigned, l long, z size_t, f float, d double, p pointer, a array, s struct
typedef struct { char k; int line; char s[72]; long long i; double f; } Token;   // k: n number, f decimal, s "text", c 'c', a word, o sign, 0 end
typedef struct { char name[24]; Type *t; int slot; bool global; } Var;
typedef struct Node Node;
typedef struct { char name[24]; Type *ret; Var *arg[6]; int nargs, slots; Node *body; bool known; } Func;
enum { NUM, DEC, STR, VAR, ASSIGN, BIN, AND, OR, NEG, NOT, INV, INC, COND, CALL, BUILTIN, INDEX, DEREF, ADDR, MEMBER, CAST, COMMA,
       S_EXPR, S_DECL, S_IF, S_WHILE, S_DO, S_FOR, S_SWITCH, S_CASE, S_DEFAULT, S_BREAK, S_CONTINUE, S_RETURN, S_BLOCK, S_EMPTY };
struct Node { int k, line; char op[4]; Type *t; Node *a, *b, *c, *d, *next; long long i; double f; Var *v; Func *fn; bool post; };
typedef struct { Type *t; long long i; double f; } Val;

static RunResult res; static Jump stop;
static Token tok[MAX_TOKENS]; static int ntok, p;
static Node nodes[MAX_NODES]; static int nnodes;
static Type types[MAX_TYPES]; static int ntypes;
static Var vars[MAX_VARS]; static int nvars; static Var *seen[MAX_VARS]; static int nseen, scope;
static Func funcs[MAX_FUNCS]; static int nfuncs; static Func *cur;
static int loops, switches;
static unsigned char mem[MEM], state[MEM];            // state of each byte: 0 not yours, 1 no value yet, 2 fine, 3 freed, 4 read only
static int sp, hp; static struct { int at, size; bool freed; } heap[32]; static int nheap;
static int *frame, *globals; static Val ret; static bool returned, ignore; static int steps, depth; static const char *input;
static Type *Void, *Char, *Short, *Int, *Unsigned, *Long, *Size, *Float, *Double;

static void fail(RunStatus s, int line, const char *f, ...) {
    va_list a; va_start(a, f); vsnprintf(res.msg, sizeof res.msg, f, a); va_end(a);
    res.status = s; res.line = line; JUMP(stop);
}
#define BAD(...) fail(RUN_BAD_CODE, __VA_ARGS__)
#define CRASH(...) fail(RUN_CRASH, __VA_ARGS__)

// ---------- words and signs ----------
static int escape(const char **s, int line) {
    char c = *(*s)++; if (c != '\\') return c;
    c = *(*s)++;
    switch (c) { case 'n': return '\n'; case 't': return '\t'; case '0': return 0; case '\\': case '"': case '\'': return c; }
    BAD(line, "C does not know \\%c inside a text.", c ? c : ' '); return 0;
}
static void lex(const char *s) {
    int line = 1; ntok = 0;
    for (;;) {
        while (*s && isspace((unsigned char)*s)) line += *s++ == '\n';
        if (s[0] == '/' && s[1] == '/') { while (*s && *s != '\n') s++; continue; }
        if (s[0] == '/' && s[1] == '*') { while (*s && !(s[0] == '*' && s[1] == '/')) line += *s++ == '\n'; if (*s) s += 2; continue; }
        if (*s == '#') { while (*s && *s != '\n') s++; continue; }              // #include lines
        if (ntok >= MAX_TOKENS - 1) BAD(line, "This program is too long.");
        Token *t = &tok[ntok]; memset(t, 0, sizeof *t); t->line = line;
        if (!*s) return;
        ntok++;
        if (isdigit((unsigned char)*s) || (*s == '.' && isdigit((unsigned char)s[1]))) {
            char *e1, *e2; t->i = strtoll(s, &e1, 10); t->f = strtod(s, &e2); t->k = 'n';
            if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { t->i = strtoll(s, &e1, 16); s = e1; }
            else if (e2 > e1) { t->k = 'f'; s = e2; if (*s == 'f' || *s == 'F') { t->i = 1; s++; } } else s = e1;
            while (t->k == 'n' && strchr("uUlL", *s) && *s) s++;
            snprintf(t->s, sizeof t->s, "a number");
            if (isalpha((unsigned char)*s) || *s == '_') BAD(line, "A name cannot start with a digit, and 2n needs a * in between: 2 * n.");
        } else if (isalpha((unsigned char)*s) || *s == '_') {
            int n = 0; t->k = 'a'; while (isalnum((unsigned char)*s) || *s == '_') { if (n < 23) t->s[n++] = *s; s++; }
        } else if (*s == '"') {
            int n = 0; t->k = 's'; s++;
            while (*s != '"') { if (!*s || *s == '\n') BAD(line, "A text never ends: a \" is missing."); if (n >= 70) BAD(line, "This text is too long."); t->s[n++] = (char)escape(&s, line); }
            t->i = n; s++;
        } else if (*s == '\'') {
            t->k = 'c'; s++; if (*s == '\'') BAD(line, "There is nothing between the single quotes.");
            t->i = escape(&s, line); if (*s != '\'') BAD(line, "Single quotes hold exactly one character. Text needs double quotes.");
            s++;
        } else {
            static const char *signs[] = {"<<=", ">>=", "++", "--", "&&", "||", "==", "!=", "<=", ">=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "->", "<<", ">>"};
            t->k = 'o'; for (int i = 0; i < 21 && !t->s[0]; i++) if (!strncmp(s, signs[i], strlen(signs[i]))) strcpy(t->s, signs[i]);
            if (!t->s[0]) { if (!strchr("+-*/%=<>!&|^~?:;,.(){}[]", *s)) BAD(line, "C does not use the sign %c here.", *s); t->s[0] = *s; }
            s += strlen(t->s);
        }
    }
}
static bool is(const char *s) { return (tok[p].k == 'o' || tok[p].k == 'a') && !strcmp(tok[p].s, s); }
static bool take(const char *s) { if (!is(s)) return false; p++; return true; }
static int line_now(void) { return tok[p].line; }
static void need(const char *s) {
    if (take(s)) return;
    int line = p ? tok[p - 1].line : 1;
    if (strchr(";)]}", s[0])) BAD(line, "A %s is missing.", s);
    if (!strcmp(s, "(")) BAD(line, "Round brackets ( ) are missing after %s.", p ? tok[p - 1].s : "that");
    BAD(line, "C expected a %s here.", s);
}

// ---------- types ----------
static Type *new_type(char k, int size) { if (ntypes >= MAX_TYPES) BAD(line_now(), "This program is too long."); Type *t = &types[ntypes++]; memset(t, 0, sizeof *t); t->k = k; t->size = size; return t; }
static Type *ptr(Type *to) { Type *t = new_type('p', 8); t->to = to; return t; }
static Type *arr(Type *to, int n) { Type *t = new_type('a', to->size * (n > 0 ? n : 0)); t->to = to; t->n = n; t->first = ptr(to); return t; }
static bool whole(Type *t) { return strchr("chiulz", t->k) != NULL; }
static bool number(Type *t) { return whole(t) || t->k == 'f' || t->k == 'd'; }
static bool same(Type *a, Type *b) { return a == b || (a->k == b->k && (a->k == 'p' || a->k == 'a' ? same(a->to, b->to) && (a->k == 'p' || a->n == b->n) : a->k == 's' ? !strcmp(a->tag, b->tag) : true)); }
static Type *decay(Type *t) { return t->k == 'a' ? t->first : t; }
static bool type_word(int at) {
    static const char *w[] = {"int", "char", "float", "double", "void", "long", "short", "unsigned", "signed", "const", "struct", "size_t", "static"};
    if (tok[at].k == 'a') for (int i = 0; i < 13; i++) if (!strcmp(tok[at].s, w[i])) return true;
    return false;
}
static Type *declarator(Type *t, char *name); static Node *assign(void); static Node *expr(void);
static Type *base_type(void) {
    Type *t = NULL; bool un = false, any = false;
    while (type_word(p)) {
        any = true;
        if (take("const") || take("static") || take("signed")) continue;
        if (take("unsigned")) { un = true; continue; }
        if (is("int") && (t == Short || t == Long)) { p++; continue; }
        if (is("long") && t == Long) { p++; continue; }
        if (is("double") && t == Long) { p++; t = Double; continue; }
        if (t) BAD(line_now(), "Two types in a row: %s does not belong here.", tok[p].s);
        if (take("struct")) {
            if (tok[p].k != 'a') BAD(line_now(), "A struct needs a name.");
            const char *tag = tok[p++].s; for (int i = 0; i < ntypes; i++) if (types[i].k == 's' && !strcmp(types[i].tag, tag)) t = &types[i];
            if (take("{")) {
                if (t) BAD(line_now(), "struct %s already exists.", tag);
                t = new_type('s', 0); snprintf(t->tag, sizeof t->tag, "%s", tag);
                while (!take("}")) {
                    if (!type_word(p)) BAD(line_now(), "Every field of a struct needs a type.");
                    Type *b = base_type();
                    do { if (t->nf >= 8) BAD(line_now(), "Too many fields."); Field *f = &t->f[t->nf]; f->t = declarator(b, f->name); int al = f->t->k == 'a' ? f->t->to->size : f->t->size > 8 ? 8 : f->t->size; if (al < 1) al = 1; t->size = (t->size + al - 1) / al * al; f->at = t->size; t->size += f->t->size; t->nf++; } while (take(","));
                    need(";");
                }
                t->size = (t->size + 3) / 4 * 4; for (int i = 0; i < t->nf; i++) if (t->f[i].t->size == 8) t->size = (t->size + 7) / 8 * 8;
            } else if (!t) BAD(line_now(), "C does not know a struct called %s.", tag);
            continue;
        }
        const char *w = tok[p++].s;
        t = !strcmp(w, "int") ? Int : !strcmp(w, "char") ? Char : !strcmp(w, "float") ? Float : !strcmp(w, "double") ? Double : !strcmp(w, "void") ? Void : !strcmp(w, "long") ? Long : !strcmp(w, "short") ? Short : Size;
    }
    if (!any) BAD(line_now(), "C expected a type here, like int.");
    if (!t) t = Int;
    return un && t == Int ? Unsigned : un && t == Long ? Size : t;
}
static long long constant(void);
static Type *array_part(Type *t) {
    if (!take("[")) return t;
    int n = -1; if (!is("]")) { n = (int)constant(); if (n < 1 || n > 2000) BAD(line_now(), "An array needs a size of 1 or more."); }
    need("]"); t = array_part(t); if (n > 0 && (long long)t->size * n > 8000) BAD(line_now(), "This array is too big.");
    return arr(t, n);
}
static Type *declarator(Type *t, char *name) {
    while (take("*")) { while (take("const")) {} t = ptr(t); }
    if (take("&")) BAD(line_now(), "& cannot be part of a new variable. That is C++.");
    if (tok[p].k != 'a' || type_word(p)) BAD(line_now(), "A name is missing after the type.");
    snprintf(name, 24, "%s", tok[p++].s); return array_part(t);
}

// ---------- expressions ----------
static Node *node(int k, Type *t, Node *a, Node *b) { if (nnodes >= MAX_NODES) BAD(line_now(), "This program is too long."); Node *n = &nodes[nnodes++]; memset(n, 0, sizeof *n); n->k = k; n->t = t; n->a = a; n->b = b; n->line = p ? tok[p - 1].line : 1; return n; }
static Node *num(long long v) { Node *n = node(NUM, Int, 0, 0); n->i = v; return n; }
static const char *name_of(Node *n) { return n->k == VAR ? n->v->name : n->k == INDEX && n->a->k == VAR ? n->a->v->name : n->k == CALL ? n->fn->name : "this"; }
static bool can_change(Node *n) { return n->k == VAR || n->k == INDEX || n->k == DEREF || n->k == MEMBER; }
static void value_needed(Node *n) { if (n->t->k == 'v') BAD(n->line, "%s is void, so it gives nothing back.", n->k == CALL ? n->fn->name : "That function"); }
static Node *conv(Node *n, Type *t) {                 // use n where a value of type t is needed
    Type *f = decay(n->t); value_needed(n);
    if (t->k == 'a') BAD(n->line, "C cannot replace a whole array with =. Change one item at a time.");
    if (number(t) && f->k == 'p') BAD(n->line, "This place needs a number, but it gets an address.");
    if (t->k == 'p' && number(f) && !(n->k == NUM && n->i == 0)) BAD(n->line, "A pointer needs an address, but it gets a number. Maybe a & is missing?");
    if (t->k == 'p' && f->k == 'p' && !same(t->to, f->to) && t->to->k != 'v' && f->to->k != 'v') BAD(n->line, "This pointer points to a different type.");
    if ((t->k == 's' || f->k == 's') && !same(t, f)) BAD(n->line, "A struct and a single value do not fit together.");
    return node(CAST, t, n, 0);
}
static Type *common(Type *a, Type *b) { const char *order = "dfzlu"; for (int i = 0; order[i]; i++) if (a->k == order[i] || b->k == order[i]) return a->k == order[i] ? a : b; return Int; }
static Node *binary_node(const char *op, Node *a, Node *b) {
    value_needed(a); value_needed(b);
    Type *x = decay(a->t), *y = decay(b->t), *t = NULL; bool compare = strchr("<>=!", op[0]) && strcmp(op, "<<") && strcmp(op, ">>");
    if (x->k == 's' || y->k == 's') BAD(a->line, "%s does not work on a whole struct. Pick a field with a dot.", op);
    if (x->k == 'p' || y->k == 'p') {
        if (compare) { if (x->k != y->k && !(b->k == NUM && !b->i) && !(a->k == NUM && !a->i)) BAD(a->line, "This compares an address with a number."); t = Int; }
        else if (op[0] == '+' && x->k != y->k) { if (x->k != 'p') { Node *s = a; a = b; b = s; x = y; } t = x; }
        else if (op[0] == '-' && x->k == 'p') t = y->k == 'p' ? Long : x;
        else BAD(a->line, "%s does not work on addresses or texts.", op);
        if (t->k == 'p' && !whole(decay(b->t))) BAD(a->line, "Only whole numbers can be added to an address.");
    } else {
        t = compare ? Int : op[0] == '<' || op[0] == '>' ? common(x, Int) : common(x, y);
        if (strchr("%&|^", op[0]) || !strcmp(op, "<<") || !strcmp(op, ">>")) if (!whole(x) || !whole(y)) BAD(a->line, "%s works only with whole numbers.", op);
    }
    Node *n = node(BIN, t, a, b); snprintf(n->op, 4, "%s", op); return n;
}
static Node *condition(Node *n) { value_needed(n); if (n->t->k == 's') BAD(n->line, "A whole struct cannot be true or false."); return n; }

typedef enum { F_PRINTF, F_PUTS, F_PUTCHAR, F_SCANF, F_STRLEN, F_STRCPY, F_STRCAT, F_STRCMP, F_MALLOC, F_CALLOC, F_FREE, F_ABS, F_SQRT, F_POW, F_TOUPPER, F_TOLOWER, F_ISDIGIT, F_ISALPHA, F_COUNT } Lib;
static const struct { const char *name, *args; char ret; } LIB[F_COUNT] = {     // s text, i whole number, d decimal, v any pointer, . anything
    {"printf", "s.", 'i'}, {"puts", "s", 'i'}, {"putchar", "i", 'i'}, {"scanf", "s.", 'i'}, {"strlen", "s", 'z'}, {"strcpy", "ss", 's'}, {"strcat", "ss", 's'}, {"strcmp", "ss", 'i'},
    {"malloc", "i", 'v'}, {"calloc", "ii", 'v'}, {"free", "v", 0}, {"abs", "i", 'i'}, {"sqrt", "d", 'd'}, {"pow", "dd", 'd'}, {"toupper", "i", 'i'}, {"tolower", "i", 'i'}, {"isdigit", "i", 'i'}, {"isalpha", "i", 'i'} };

static Node *call(const char *name, int line) {
    Node *n = NULL, **tail; Func *f = NULL; int lib = -1, count = 0;
    for (int i = 1; i < nfuncs; i++) if (!strcmp(funcs[i].name, name)) f = &funcs[i];
    for (int i = 0; i < F_COUNT && !f; i++) if (!strcmp(LIB[i].name, name)) lib = i;
    if (!f && lib < 0) {
        char low[24]; int k = 0; for (; name[k]; k++) low[k] = (char)tolower((unsigned char)name[k]); low[k] = 0;
        for (int i = 0; i < F_COUNT; i++) if (!strcmp(LIB[i].name, low) || (!strcmp(name, "print") && !i)) BAD(line, "C does not know %s. Did you mean %s?", name, LIB[i].name);
        for (int i = 0; i < nseen; i++) if (!strcmp(seen[i]->name, name)) BAD(line, "%s is a variable, not a function. Round brackets do not belong after it.", name);
        BAD(line, "C does not know a function called %s.", name);
    }
    if (f) { n = node(CALL, f->ret, 0, 0); n->fn = f; }
    else { char r = LIB[lib].ret; n = node(BUILTIN, r == 'i' ? Int : r == 'z' ? Size : r == 'd' ? Double : r == 's' ? ptr(Char) : r == 'v' ? ptr(Void) : Void, 0, 0); n->i = lib; }
    n->line = line; tail = &n->a; int want = f ? f->nargs : (int)strlen(LIB[lib].args); bool more = !f && LIB[lib].args[want - 1] == '.'; if (more) want--;
    if (!is(")")) do {
        Node *a = assign(); value_needed(a);
        if (f && count < want) a = conv(a, f->arg[count]->t);
        else if (!f && count < want) {
            char c = LIB[lib].args[count]; Type *d = decay(a->t);
            if (c == 's' && !(d->k == 'p' && d->to->k == 'c')) BAD(line, count || lib > F_SCANF ? "%s needs a text here." : "%s must start with a text in double quotes.", name);
            if (c == 'v' && d->k != 'p') BAD(line, "%s needs a pointer, but this is a number.", name);
            if (c != 's' && c != 'v') a = conv(a, c == 'd' ? Double : lib == F_MALLOC || lib == F_CALLOC ? Size : Int);
        }
        *tail = node(COMMA, a->t, a, 0); tail = &(*tail)->next; count++;
    } while (take(","));
    need(")");
    if (count < want || (count > want && !more)) BAD(line, want == 1 ? "%s needs %d value in its brackets, not %d." : "%s needs %d values in its brackets, not %d.", name, want, count);
    return n;
}
static int put_text(const char *s, int n) {           // a "text" in the program: kept in memory, read only
    int at = sp; if (at + n + 1 + GAP > MEM / 4) BAD(line_now(), "This program is too long.");
    memcpy(mem + at, s, n); mem[at + n] = 0; memset(state + at, 4, n + 1); sp = (at + n + 1 + GAP + 7) / 8 * 8; return at;
}
static Node *primary(void) {
    Token *t = &tok[p]; Node *n;
    switch (t->k) {
        case 'n': p++; n = num(t->i); if (t->i > 2147483647LL) n->t = Long; return n;
        case 'f': p++; n = node(DEC, t->i ? Float : Double, 0, 0); n->f = t->i ? (float)t->f : t->f; return n;
        case 'c': p++; return num(t->i);
        case 's': p++; n = node(STR, arr(Char, (int)t->i + 1), 0, 0); n->i = put_text(t->s, (int)t->i); return n;
        case 'a':
            if (type_word(p)) BAD(t->line, "The type %s does not belong here.", t->s);
            for (int i = nseen - 1; i >= 0; i--) if (!strcmp(seen[i]->name, t->s)) { p++; if (is("(")) break; n = node(VAR, seen[i]->t, 0, 0); n->v = seen[i]; return n; }
            if (tok[p].k == 'a' && tok[p + 1].k == 'o' && !strcmp(tok[p + 1].s, "(")) p++;
            if (is("(")) { p++; return call(t->s, t->line); }
            if (!strcmp(t->s, "NULL")) { p++; n = num(0); return n; }
            for (int i = 1; i < nfuncs; i++) if (!strcmp(funcs[i].name, t->s)) BAD(t->line, "%s is a function, so it needs round brackets ( ).", t->s);
            for (int i = 0; i < F_COUNT; i++) if (!strcmp(LIB[i].name, t->s)) BAD(t->line, "%s is a function, so it needs round brackets ( ).", t->s);
            for (int i = 0; i < nseen; i++) { const char *a = seen[i]->name, *b = t->s; while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b)) a++, b++; if (!*a && !*b) BAD(t->line, "C does not know %s. Did you mean %s, with other capitals?", t->s, seen[i]->name); }
            BAD(t->line, "C does not know the name %s.", t->s);
        default: break;
    }
    if (take("(")) { n = expr(); need(")"); return n; }
    if (!t->k) BAD(p ? tok[p - 1].line : 1, "Something is missing at the end.");
    BAD(t->line, "C did not expect %s here.", t->s); return NULL;
}
static Node *postfix(void) {
    Node *n = primary();
    for (;;) {
        int line = line_now();
        if (take("[")) {
            Node *i = expr(); need("]"); if (n->t->k != 'a' && n->t->k != 'p') BAD(line, "[ ] works on arrays, and %s is not an array.", name_of(n));
            if (!whole(i->t)) BAD(line, "The number in [ ] must be a whole number.");
            if (n->t->to->k == 'v') BAD(line, "C does not know what this pointer points to.");
            n = node(INDEX, n->t->to, n, i);
        } else if (is(".") || is("->")) {
            bool arrow = is("->"); p++; Type *s = arrow && n->t->k == 'p' ? n->t->to : n->t;
            if (arrow && n->t->k == 's') BAD(line, "%s is not a pointer, so use a dot instead of ->.", name_of(n));
            if (!arrow && n->t->k == 'p' && n->t->to->k == 's') BAD(line, "%s is a pointer, so use -> instead of the dot.", name_of(n));
            if (s->k != 's') BAD(line, "%s is not a struct, so it has no fields.", name_of(n));
            if (tok[p].k != 'a') BAD(line, "The name of a field is missing.");
            Field *f = NULL; for (int i = 0; i < s->nf; i++) if (!strcmp(s->f[i].name, tok[p].s)) f = &s->f[i];
            if (!f) BAD(line, "struct %s has no field called %s.", s->tag, tok[p].s);
            p++; n = node(MEMBER, f->t, n, 0); n->i = f->at; n->post = arrow;
        } else if (is("++") || is("--")) {
            if (!can_change(n) || (!number(n->t) && n->t->k != 'p')) BAD(line, "%s needs a variable in front of it.", tok[p].s);
            Node *u = node(INC, n->t, n, 0); u->i = is("++") ? 1 : -1; u->post = true; p++; n = u;
        } else return n;
    }
}
static Node *unary(void) {
    int line = line_now(); Node *n;
    if (is("(") && type_word(p + 1)) {                // a cast like (double)
        p++; Type *t = base_type(); while (take("*")) t = ptr(t);
        need(")"); n = unary(); value_needed(n); Type *f = decay(n->t);
        if (t->k == 'v' || t->k == 's' || f->k == 's' || ((t->k == 'p') != (f->k == 'p') && !(whole(t) || whole(f)))) BAD(line, "C cannot turn one into the other here.");
        return node(CAST, t, n, 0);
    }
    if (take("sizeof")) {
        Type *t; if (is("(") && type_word(p + 1)) { p++; t = base_type(); while (take("*")) t = ptr(t); t = array_part(t); need(")"); } else t = unary()->t;
        if (t->k == 'v') BAD(line, "void has no size.");
        n = num(t->size); n->t = Size; return n;
    }
    if (is("++") || is("--")) { int d = is("++") ? 1 : -1; p++; Node *a = unary(); if (!can_change(a) || (!number(a->t) && a->t->k != 'p')) BAD(line, "%s needs a variable.", d > 0 ? "++" : "--"); n = node(INC, a->t, a, 0); n->i = d; return n; }
    if (take("&")) { Node *a = unary(); if (!can_change(a) && a->k != STR) BAD(line, "& needs a variable: only variables have an address."); return node(ADDR, ptr(a->t), a, 0); }
    if (take("*")) {
        Node *a = unary(); Type *t = decay(a->t); if (t->k != 'p') BAD(line, "* follows a pointer, but %s is not a pointer.", name_of(a));
        if (t->to->k == 'v') BAD(line, "C does not know what this pointer points to.");
        return node(DEREF, t->to, a, 0);
    }
    if (is("-") || is("+") || is("!") || is("~")) {
        char o = tok[p++].s[0]; Node *a = unary(); value_needed(a);
        if (o == '!') return node(NOT, Int, condition(a), 0);
        if (!number(a->t) || (o == '~' && !whole(a->t))) BAD(line, "%c works only with numbers.", o);
        return o == '+' ? a : node(o == '-' ? NEG : INV, common(a->t, Int), a, 0);
    }
    return postfix();
}
static int strength(void) {
    static const char *level[10] = {" || ", " && ", " | ", " ^ ", " & ", " == != ", " < > <= >= ", " << >> ", " + - ", " * / % "};
    char w[8]; if (tok[p].k != 'o') return 0;
    snprintf(w, sizeof w, " %s ", tok[p].s); for (int i = 0; i < 10; i++) if (strstr(level[i], w)) return i + 1;
    return 0;
}
static Node *binary(int least) {
    Node *a = unary();
    for (int s; (s = strength()) >= least && s;) {
        const char *op = tok[p++].s; Node *b = binary(s + 1);
        a = s <= 2 ? node(s == 1 ? OR : AND, Int, condition(a), condition(b)) : binary_node(op, a, b);
    }
    return a;
}
static Node *choose(void) {
    Node *c = binary(1); if (!take("?")) return c;
    condition(c); Node *a = expr(); need(":"); Node *b = choose(); value_needed(a); value_needed(b);
    Type *x = decay(a->t), *y = decay(b->t);
    if (number(x) != number(y) && !(a->k == NUM && !a->i) && !(b->k == NUM && !b->i)) BAD(c->line, "Both sides of the : must be the same kind of value.");
    Node *n = node(COND, number(x) && number(y) ? common(x, y) : x->k == 'p' || x->k == 's' ? x : y, a, b); n->c = c; return n;
}
static Node *assign(void) {
    Node *a = choose(); static const char *ops = " = += -= *= /= %= <<= >>= &= |= ^= "; char w[8]; if (tok[p].k != 'o') return a;
    snprintf(w, sizeof w, " %s ", tok[p].s); if (!strstr(ops, w)) return a;
    int line = line_now(); const char *op = tok[p++].s;
    if (!can_change(a)) BAD(line, "The left side of %s must be a variable.", op);
    if (a->t->k == 'a') BAD(line, "C cannot replace a whole array with =. Change one item at a time.");
    Node *b = assign(), *n = node(ASSIGN, a->t, a, 0); n->line = line;
    if (op[0] == '=') n->b = conv(b, a->t);
    else { n->op[0] = op[0]; if (op[1] == op[0]) n->op[1] = op[0]; Node *test = binary_node(n->op, a, b); if ((a->t->k == 'p') != (test->t->k == 'p')) BAD(line, a->t->k == 'p' ? "%s does not work on a pointer." : "%s cannot mix a number with an address or a text.", op); n->b = b; n->c = test; }
    return n;
}
static Node *expr(void) { Node *a = assign(); while (take(",")) { Node *b = assign(); a = node(COMMA, b->t, a, b); a->post = true; } return a; }

// ---------- statements ----------
static Node *statement(void);
static Var *new_var(const char *name, Type *t) {
    for (int i = nseen - 1; i >= scope; i--) if (!strcmp(seen[i]->name, name)) BAD(tok[p - 1].line, "%s already exists. To change it, leave out the type.", name);
    if (nvars >= MAX_VARS || cur->slots >= SLOTS) BAD(line_now(), "This program is too long.");
    Var *v = &vars[nvars++]; *v = (Var){.t = t, .slot = cur->slots++, .global = cur == funcs}; snprintf(v->name, sizeof v->name, "%s", name);
    return seen[nseen++] = v;
}
static Node **first_values(Type *t, int at, Node **tail, bool top) {       // = 5, = "text" or = {1, 2, 3}
    if (t->k == 'a' && tok[p].k == 's') {
        if (t->to->k != 'c') BAD(line_now(), "A text only fits in an array of char.");
        Node *s = primary(); if (t->n < 0) { t->n = s->t->n; t->size = t->n; } if (s->t->n - 1 > t->n) BAD(s->line, "The text is too long for this array.");
        Node *n = node(CAST, t, s, 0); n->i = at; *tail = n; return &n->next;
    }
    if (t->k != 'a' && t->k != 's') { bool br = take("{"); Node *n = node(CAST, t, conv(assign(), t), 0); n->i = at; if (br) need("}"); *tail = n; return &n->next; }
    if (t->k == 's' && !is("{")) { Node *n = node(CAST, t, conv(assign(), t), 0); n->i = at; *tail = n; return &n->next; }
    if (!take("{")) BAD(line_now(), "An array gets its first values in curly brackets: { }.");
    int i = 0; for (; !is("}"); i++) {
        if (t->k == 's' ? i >= t->nf : t->n >= 0 && i >= t->n) BAD(line_now(), "Too many values between the { }.");
        tail = t->k == 's' ? first_values(t->f[i].t, at + t->f[i].at, tail, false) : first_values(t->to, at + i * t->to->size, tail, false);
        if (!take(",")) break;
    }
    need("}"); if (t->k == 'a' && t->n < 0) { if (!top || !i) BAD(line_now(), "This array needs a size."); t->n = i; t->size = i * t->to->size; }
    return tail;
}
static Node *declaration(Type *base) {                // after the type:  a = 1, *b, c[3];
    Node *first = NULL, **tail = &first;
    if (take(";")) return node(S_EMPTY, 0, 0, 0);
    do {
        char name[24]; Type *t = declarator(base, name); if (t->k == 'v') BAD(tok[p - 1].line, "A variable cannot be void.");
        Node *n = node(S_DECL, t, 0, 0); n->v = new_var(name, t);
        if (take("=")) { first_values(t, 0, &n->a, true); n->i = 1; }
        else if (is("==")) BAD(line_now(), "== compares. A single = gives %s its value.", name);
        if (t->k == 'a' && t->n < 0) BAD(n->line, "The array %s needs a size.", name);
        *tail = n; tail = &n->next;
    } while (take(","));
    need(";"); if (!first->next) return first;
    Node *b = node(S_BLOCK, 0, first, 0); b->post = true; return b;        // post: does not end the life of its variables
}
static Node *block(void) {
    int s = scope, n0 = nseen; scope = nseen; Node *n = node(S_BLOCK, 0, 0, 0), **tail = &n->a;
    while (!is("}")) { if (!tok[p].k) BAD(tok[p - 1].line, "A } is missing at the end."); *tail = statement(); tail = &(*tail)->next; }
    p++; scope = s; nseen = n0; return n;
}
static Node *body(bool loop) { loops += loop; Node *n = statement(); if (n->k == S_DECL) BAD(n->line, "A new variable needs { } around it here."); loops -= loop; return n; }
static Node *test_in_brackets(void) { need("("); if (is(")")) BAD(line_now(), "The test between the ( ) is missing."); Node *n = condition(expr()); need(")"); return n; }
static Node *statement(void) {
    int line = line_now(); Node *n;
    if (take("{")) return block();
    if (take(";")) return node(S_EMPTY, 0, 0, 0);
    if (take("if")) { n = node(S_IF, 0, 0, 0); n->c = test_in_brackets(); n->a = body(false); if (take("else")) n->b = body(false); return n; }
    if (take("while")) { n = node(S_WHILE, 0, 0, 0); n->c = test_in_brackets(); n->a = body(true); return n; }
    if (take("do")) { n = node(S_DO, 0, 0, 0); n->a = body(true); need("while"); n->c = test_in_brackets(); need(";"); return n; }
    if (take("for")) {
        int s = scope, n0 = nseen; scope = nseen; n = node(S_FOR, 0, 0, 0); need("(");
        if (type_word(p)) n->b = declaration(base_type()); else { if (!is(";")) n->b = node(S_EXPR, 0, expr(), 0); need(";"); }
        if (!is(";")) n->c = condition(expr());
        need(";");
        if (!is(")")) n->d = expr();
        need(")"); n->a = body(true); scope = s; nseen = n0; return n;
    }
    if (take("switch")) { n = node(S_SWITCH, 0, 0, 0); n->c = test_in_brackets(); if (!whole(n->c->t)) BAD(line, "switch needs a whole number."); if (!is("{")) need("{"); switches++; n->a = statement(); switches--; return n; }
    if (is("case") || is("default")) {
        if (!switches) BAD(line, "%s only works inside a switch.", tok[p].s);
        if (take("case")) { if (is("default")) BAD(line, "default stands alone, without case."); n = node(S_CASE, 0, 0, 0); n->i = constant(); } else { p++; n = node(S_DEFAULT, 0, 0, 0); }
        if (is(";")) BAD(line, "A label ends with a colon (:), not a semicolon.");
        need(":"); return n;
    }
    if (is("break") || is("continue")) {
        bool br = take("break"); if (!br) p++;
        if (!loops && !(br && switches)) BAD(line, br ? "break only works inside a loop or a switch." : "continue only works inside a loop.");
        need(";"); return node(br ? S_BREAK : S_CONTINUE, 0, 0, 0);
    }
    if (take("return")) {
        n = node(S_RETURN, 0, 0, 0);
        if (is(";")) { if (cur->ret->k != 'v') BAD(line, "return needs a value here, because %s gives one back.", cur->name); }
        else { Node *v = expr(); if (cur->ret->k == 'v') BAD(line, "%s is void, so it cannot give a value back.", cur->name); n->a = conv(v, cur->ret); }
        need(";"); return n;
    }
    if (is("else")) BAD(line, "This else has no if right before it.");
    if (type_word(p)) return declaration(base_type());
    if (tok[p].k == 'a' && tok[p + 1].k == 'a') {      // two words in a row: a type that does not exist, like string
        bool var = false; for (int i = 0; i < nseen; i++) var |= !strcmp(seen[i]->name, tok[p].s);
        if (!var) BAD(line, "C does not know the word %s.", tok[p].s);
    }
    n = node(S_EXPR, 0, expr(), 0); if (is(":")) BAD(line, "C did not expect a : here."); need(";"); return n;
}
static Node *item(void) {                              // at the top: a function, or a line of the program
    int line = line_now(); if (!type_word(p)) return statement();
    Type *base = base_type(), *t = base; int start = p; if (take(";")) return node(S_EMPTY, 0, 0, 0);
    while (take("*")) t = ptr(t);
    if (!(tok[p].k == 'a' && tok[p + 1].k == 'o' && !strcmp(tok[p + 1].s, "("))) { p = start; return declaration(base); }
    const char *name = tok[p].s; p += 2; Func *f = NULL;
    for (int i = 1; i < nfuncs; i++) if (!strcmp(funcs[i].name, name)) f = &funcs[i];
    if (f && f->body) BAD(line, "There are two functions called %s.", name);
    if (!f) { if (nfuncs >= MAX_FUNCS) BAD(line, "This program has too many functions."); f = &funcs[nfuncs++]; memset(f, 0, sizeof *f); snprintf(f->name, sizeof f->name, "%s", name); }
    f->ret = t; f->nargs = f->slots = 0;
    Func *old = cur; int s = scope, n0 = nseen, l = loops, sw = switches; cur = f; scope = nseen; loops = switches = 0;
    if (is("void") && tok[p + 1].k == 'o' && tok[p + 1].s[0] == ')') p++;
    else if (!is(")")) do {
        if (!type_word(p)) BAD(line, "%s needs a type in front of it.", tok[p].s[0] ? tok[p].s : "The value");
        if (f->nargs >= 6) BAD(line, "Too many values.");
        char pn[24]; Type *pt = decay(declarator(base_type(), pn)); f->arg[f->nargs++] = new_var(pn, pt);
    } while (take(","));
    need(")"); if (!take(";")) { need("{"); f->body = block(); }
    cur = old; scope = s; nseen = n0; loops = l; switches = sw; return node(S_EMPTY, 0, 0, 0);
}

// ---------- memory: every access is checked ----------
static void owned(int at, int size, Node *who) {
    if (at < 64 || at > MEM - size) CRASH(who->line, "It uses a pointer that points nowhere.");
    for (int i = at; i < at + size; i++) if (!state[i] || state[i] == 3) CRASH(who->line, "It uses memory that does not belong to it.");
}
static void check(int at, int size, bool write, Node *who) {
    if (at < 64) CRASH(who->line, "It uses a pointer that points nowhere.");
    if (at > MEM - size) CRASH(who->line, "It uses memory that does not belong to it.");
    for (int i = at; i < at + size; i++) {
        if (state[i] == 0) CRASH(who->line, "It goes past the end: that place does not belong to the program.");
        if (state[i] == 3) CRASH(who->line, "It uses memory after giving it back with free.");
        if (state[i] == 4 && write) CRASH(who->line, "A text in quotes cannot be changed.");
        if (state[i] == 1 && !write) { if (who->k == VAR) CRASH(who->line, "%s is used before it has a value.", who->v->name); CRASH(who->line, "It reads a place that has no value yet."); }
    }
    if (write) memset(state + at, 2, size);
}
static int take_stack(int size) { int at = sp; if (at + size + GAP > hp) CRASH(0, "It uses too much memory."); memset(state + at, 1, size); sp = (at + size + GAP + 7) / 8 * 8; return at; }
static void drop_stack(int to) { memset(state + to, 0, sp - to); sp = to; }
static Val cast(Val v, Type *t) {
    double f = v.t->k == 'f' || v.t->k == 'd' ? v.f : v.t->k == 'z' ? (double)(unsigned long long)v.i : (double)v.i; long long i = v.t->k == 'f' || v.t->k == 'd' ? (fabs(v.f) < 9e18 ? (long long)v.f : 0) : v.i;
    Val r = {t, 0, 0};
    switch (t->k) { case 'c': r.i = (signed char)i; break; case 'h': r.i = (short)i; break; case 'i': r.i = (int)i; break; case 'u': r.i = (unsigned)i; break; case 'f': r.f = (float)f; break; case 'd': r.f = f; break; default: r.i = i; }
    return r;
}
static Val load(Type *t, int at, Node *who) {
    Val v = {t, 0, 0}; if (t->k == 'a') { v.t = t->first; v.i = at; return v; }
    if (t->k == 's') { v.i = at; return v; }
    check(at, t->size, false, who);
    switch (t->k) { case 'c': v.i = (signed char)mem[at]; break; case 'h': { short x; memcpy(&x, mem + at, 2); v.i = x; break; } case 'i': { int x; memcpy(&x, mem + at, 4); v.i = x; break; } case 'u': { unsigned x; memcpy(&x, mem + at, 4); v.i = x; break; }
        case 'f': { float x; memcpy(&x, mem + at, 4); v.f = x; break; } case 'd': memcpy(&v.f, mem + at, 8); break; default: memcpy(&v.i, mem + at, 8); }
    return v;
}
static void store(Type *t, int at, Val v, Node *who) {
    if (t->k == 's') { owned((int)v.i, t->size, who); check(at, t->size, true, who); memmove(mem + at, mem + v.i, t->size); memmove(state + at, state + v.i, t->size); return; }
    v = cast(v, t); check(at, t->size, true, who);
    switch (t->k) { case 'c': mem[at] = (unsigned char)v.i; break; case 'h': { short x = (short)v.i; memcpy(mem + at, &x, 2); break; } case 'i': case 'u': { unsigned x = (unsigned)v.i; memcpy(mem + at, &x, 4); break; }
        case 'f': { float x = (float)v.f; memcpy(mem + at, &x, 4); break; } case 'd': memcpy(mem + at, &v.f, 8); break; default: memcpy(mem + at, &v.i, 8); }
}

// ---------- running ----------
static Val eval(Node *n);
static long long minus(long long v) { return (long long)(0 - (unsigned long long)v); }      // huge numbers wrap around instead of overflowing
static long long far(long long at, long long items, int size) { return (long long)((unsigned long long)at + (unsigned long long)items * (unsigned long long)size); }
static bool truth(Val v) { return v.t->k == 'f' || v.t->k == 'd' ? v.f != 0 : v.i != 0; }
static int place(long long at, Node *who) { if (at < 0 || at > MEM) CRASH(who->line, "It uses memory that does not belong to it."); return (int)at; }
static int address(Node *n, bool edge) {              // edge: one past the last item is fine for &a[n]
    if (n->k == VAR) return (n->v->global ? globals : frame)[n->v->slot];
    if (n->k == STR) return (int)n->i;
    if (n->k == DEREF) return place(eval(n->a).i, n);
    if (n->k == MEMBER) return (n->post ? place(eval(n->a).i, n) : address(n->a, false)) + (int)n->i;
    if (n->k == INDEX) {
        long long at = n->a->t->k == 'a' ? address(n->a, false) : eval(n->a).i, i = cast(eval(n->b), Long).i; Type *t = n->a->t;
        if (t->k == 'a' && (i < 0 || i > t->n || (i == t->n && !edge))) {
            char w[40] = "that array"; if (n->a->k == VAR) strcpy(w, n->a->v->name); else if (n->a->k == INDEX && n->a->a->k == VAR) snprintf(w, sizeof w, "%s[..]", n->a->a->v->name);
            CRASH(n->line, "%s[%lld] does not exist: the last one is %s[%d].", w, i, w, t->n - 1);
        }
        at = far(at, i, n->t->size); return place(at, n);
    }
    if (n->t->k == 's') return (int)eval(n).i;         // a struct that a function gave back
    CRASH(n->line, "This has no address."); return 0;
}
static Val arith(const char *op, Val a, Val b, Type *t, int line) {
    Val r = {t, 0, 0}; bool compare = strchr("<>=!", op[0]) && op[1] != op[0]; if (!strcmp(op, "==")) compare = true;
    if (a.t->k == 'p' || b.t->k == 'p') {
        if (compare) { long long x = a.i, y = b.i; r.i = !strcmp(op, "==") ? x == y : !strcmp(op, "!=") ? x != y : !strcmp(op, "<") ? x < y : !strcmp(op, ">") ? x > y : !strcmp(op, "<=") ? x <= y : x >= y; return r; }
        if (b.t->k == 'p') { r.i = far(a.i, minus(b.i), 1) / (a.t->to->size ? a.t->to->size : 1); return r; }
        r.i = far(a.i, op[0] == '-' ? minus(cast(b, Long).i) : cast(b, Long).i, a.t->to->size); return r;
    }
    Type *c = common(a.t, b.t); if (!compare && op[0] != '<' && op[0] != '>') c = common(c, t);
    a = cast(a, c); b = cast(b, c);
    if (c->k == 'f' || c->k == 'd') {
        double x = a.f, y = b.f; if (compare) { r.i = !strcmp(op, "==") ? x == y : !strcmp(op, "!=") ? x != y : !strcmp(op, "<") ? x < y : !strcmp(op, ">") ? x > y : !strcmp(op, "<=") ? x <= y : x >= y; return r; }
        Val v = {c, 0, op[0] == '+' ? x + y : op[0] == '-' ? x - y : op[0] == '*' ? x * y : y != 0 ? x / y : 0}; if (op[0] == '/' && y == 0) CRASH(line, "It divides by zero."); return cast(v, t);
    }
    bool un = c->k == 'z' || c->k == 'u'; unsigned long long x = (unsigned long long)a.i, y = (unsigned long long)b.i; long long v = 0;
    if (compare) { int k = un ? (x > y) - (x < y) : (a.i > b.i) - (a.i < b.i); r.i = !strcmp(op, "==") ? k == 0 : !strcmp(op, "!=") ? k != 0 : !strcmp(op, "<") ? k < 0 : !strcmp(op, ">") ? k > 0 : !strcmp(op, "<=") ? k <= 0 : k >= 0; return r; }
    if (strchr("/%", op[0]) && !b.i) CRASH(line, "It divides by zero.");
    if ((op[0] == '<' || op[0] == '>') && (b.i < 0 || b.i > 63)) CRASH(line, "It shifts by too many bits.");
    switch (op[0]) {
        case '+': v = (long long)(x + y); break; case '-': v = (long long)(x - y); break; case '*': v = (long long)(x * y); break;
        case '/': v = un ? (long long)(x / y) : b.i == -1 ? (long long)(0 - x) : a.i / b.i; break; case '%': v = un ? (long long)(x % y) : b.i == -1 ? 0 : a.i % b.i; break;
        case '&': v = a.i & b.i; break; case '|': v = a.i | b.i; break; case '^': v = a.i ^ b.i; break; case '<': v = (long long)(x << y); break; case '>': v = a.i >> b.i; break;
    }
    return cast((Val){Long, v, 0}, t);
}
static void print(const char *s) { size_t n = strlen(res.out); if (n + strlen(s) >= sizeof res.out - 1) fail(RUN_ENDLESS, 0, "It prints without end."); strcpy(res.out + n, s); }
static int text_at(Val v, char *out, int max, Node *who) { int n = 0; for (int at = place(v.i, who);; at++, n++) { check(at, 1, false, who); if (n < max - 1) out[n] = (char)mem[at]; if (!mem[at]) break; } if (max) out[n < max - 1 ? n : max - 1] = 0; return n; }
static const char *kind(Type *t) { return t->k == 'p' ? (t->to->k == 'c' ? "a text" : "an address") : t->k == 'f' || t->k == 'd' ? "a decimal number" : t->k == 's' ? "a struct" : "a whole number"; }
static int print_format(Node *n) {
    char f[200], part[400], spec[24]; Node *a = n->a->next; text_at(eval(n->a->a), f, sizeof f, n); int before = (int)strlen(res.out);
    for (const char *s = f; *s;) {
        if (*s != '%') { part[0] = *s++; part[1] = 0; print(part); continue; }
        if (s[1] == '%') { print("%"); s += 2; continue; }
        int k = 0; spec[k++] = *s++; while (*s && strchr("-+ 0#.123456789", *s) && k < 7) spec[k++] = *s++;
        while (*s && strchr("lhz", *s)) s++;
        char c = *s ? *s++ : 0; if (!c || !strchr("diuxcsfgep", c)) CRASH(n->line, "printf does not know the code %%%c.", c ? c : ' ');
        if (!a) CRASH(n->line, "%%%c needs a value after the comma, but there is none.", c);
        Val v = eval(a->a); Type *t = v.t; a = a->next; bool dec = t->k == 'f' || t->k == 'd';
        if (strchr("diuxc", c) && !whole(t)) CRASH(n->line, "%%%c prints a %s, but this is %s.", c, c == 'c' ? "character" : "whole number", kind(t));
        if (strchr("fge", c) && !dec) CRASH(n->line, "%%%c prints a decimal number, but this is %s.", c, kind(t));
        if (c == 's' && !(t->k == 'p' && t->to->k == 'c')) CRASH(n->line, "%%s prints a text, but this is %s.", kind(t));
        if (c == 's') { char str[200]; text_at(v, str, sizeof str, n); spec[k] = 's'; spec[k + 1] = 0; snprintf(part, sizeof part, spec, str); }
        else if (c == 'c') { spec[k] = 'c'; spec[k + 1] = 0; snprintf(part, sizeof part, spec, (int)v.i); }
        else if (dec) { spec[k] = c; spec[k + 1] = 0; snprintf(part, sizeof part, spec, v.f); }
        else if (c == 'p') { if (t->k != 'p') CRASH(n->line, "%%p prints an address, but this is %s.", kind(t)); snprintf(part, sizeof part, "0x%llx", v.i); }
        else { spec[k] = spec[k + 1] = 'l'; spec[k + 2] = c; spec[k + 3] = 0; snprintf(part, sizeof part, spec, t->k == 'i' && strchr("ux", c) ? (long long)(unsigned)v.i : v.i); }
        print(part);
    }
    return (int)strlen(res.out) - before;
}
static int scan_format(Node *n) {
    char f[100]; Node *a = n->a->next; text_at(eval(n->a->a), f, sizeof f, n); int count = 0;
    for (const char *s = f; *s;) {
        if (isspace((unsigned char)*s)) { while (isspace((unsigned char)*input)) input++; s++; continue; }
        if (*s != '%') { if (*input != *s) return count; input++; s++; continue; }
        s++; bool l = false; if (isdigit((unsigned char)*s) || *s == '.') CRASH(n->line, "scanf cannot use %.2s here: numbers are only for printing.", s); while (*s == 'l') { l = true; s++; }
        char c = *s ? *s++ : ' '; if (!strchr("difcs", c)) CRASH(n->line, "scanf does not know the code %%%c.", c);
        if (!a) CRASH(n->line, "scanf needs to know where to store the value: add a variable.");
        if (decay(a->a->t)->k != 'p') CRASH(n->line, "scanf needs an address. Put a & in front of the variable.");
        Val v = eval(a->a); a = a->next;
        Type *t = v.t->to; char want = c == 'f' ? (l ? 'd' : 'f') : c == 'c' || c == 's' ? 'c' : l ? 'l' : 'i';
        if (t->k != want) CRASH(n->line, "%%%s%c does not match the variable: it holds %s%s.", l ? "l" : "", c, kind(t), t->k == 'd' && c == 'f' ? " of type double" : "");
        if (c != 'c') while (isspace((unsigned char)*input)) input++;
        if (!*input) return count ? count : -1;
        char *end; if (c == 'f') { double d = strtod(input, &end); if (end == input) return count; store(t, place(v.i, n), (Val){Double, 0, d}, n); input = end; }
        else if (c == 'c') store(t, place(v.i, n), (Val){Int, *input++, 0}, n);
        else if (c == 's') { int at = place(v.i, n); while (*input && !isspace((unsigned char)*input)) store(Char, at++, (Val){Int, *input++, 0}, n); store(Char, at, (Val){Int, 0, 0}, n); }
        else { long long d = strtoll(input, &end, 10); if (end == input) return count; store(t, place(v.i, n), (Val){Long, d, 0}, n); input = end; }
        count++;
    }
    return count;
}
static Val library(Node *n) {
    Val r = {n->t, 0, 0}, a = {Int, 0, 0}, b = a; char s[300], t[300]; int lib = (int)n->i;
    if (lib == F_PRINTF) { r.i = print_format(n); return r; }
    if (lib == F_SCANF) { r.i = scan_format(n); return r; }
    a = eval(n->a->a); if (n->a->next) b = eval(n->a->next->a);
    switch (lib) {
        case F_PUTS: text_at(a, s, sizeof s, n); print(s); print("\n"); break;
        case F_PUTCHAR: s[0] = (char)a.i; s[1] = 0; print(s); r.i = a.i; break;
        case F_STRLEN: r.i = text_at(a, s, 0, n); break;
        case F_STRCMP: text_at(a, s, sizeof s, n); text_at(b, t, sizeof t, n); r.i = strcmp(s, t); r.i = (r.i > 0) - (r.i < 0); break;
        case F_STRCPY: case F_STRCAT: { int at = place(a.i, n) + (lib == F_STRCAT ? text_at(a, s, 0, n) : 0), len = text_at(b, t, sizeof t, n); for (int i = 0; i <= len && i < 299; i++) store(Char, at + i, (Val){Int, t[i], 0}, n); r.i = a.i; break; }
        case F_MALLOC: case F_CALLOC: {
            long long size = lib == F_CALLOC ? far(0, a.i, b.i > 8000 || b.i < 0 ? 8001 : (int)b.i) : a.i; if (size < 1 || size > 8000 || nheap >= 32 || hp - size - GAP < sp + 4000) CRASH(n->line, "malloc cannot give that much memory.");
            hp = (hp - (int)size - GAP) / 16 * 16; memset(mem + hp, 0, size); memset(state + hp, lib == F_CALLOC ? 2 : 1, size); heap[nheap].at = hp; heap[nheap].size = (int)size; heap[nheap++].freed = false; r.i = hp; break; }
        case F_FREE: {
            if (!a.i) break;
            int i = 0; while (i < nheap && heap[i].at != a.i) i++;
            if (i == nheap) CRASH(n->line, "free needs the same address that malloc gave you.");
            if (heap[i].freed) CRASH(n->line, "It frees the same memory twice.");
            heap[i].freed = true; memset(state + heap[i].at, 3, heap[i].size); break; }
        case F_ABS: r.i = a.i < 0 ? minus(a.i) : a.i; break;
        case F_SQRT: r.f = a.f >= 0 ? sqrt(a.f) : 0; break;
        case F_POW: r.f = pow(a.f, b.f); break;
        case F_TOUPPER: r.i = toupper((int)a.i & 127); break;
        case F_TOLOWER: r.i = tolower((int)a.i & 127); break;
        case F_ISDIGIT: r.i = isdigit((int)a.i & 127) != 0; break;
        case F_ISALPHA: r.i = isalpha((int)a.i & 127) != 0; break;
    }
    return r;
}
static int run(Node *n);
static Val call_function(Node *n) {
    Func *f = n->fn; bool skip = ignore; ignore = false; if (!f->body) CRASH(n->line, "The function %s has no body.", f->name);
    if (++depth > DEPTH) fail(RUN_ENDLESS, n->line, "%s keeps calling itself and never stops.", f->name);
    Val v[6]; int k = 0; for (Node *a = n->a; a; a = a->next) v[k++] = eval(a->a);
    int slots[SLOTS] = {0}, *old = frame, mark = sp;
    for (int i = 0; i < k; i++) { slots[f->arg[i]->slot] = take_stack(f->arg[i]->t->size); }
    frame = slots; for (int i = 0; i < k; i++) store(f->arg[i]->t, slots[f->arg[i]->slot], v[i], n);
    returned = false; ret = (Val){f->ret, 0, 0}; run(f->body); bool gave = returned; returned = false;
    frame = old; drop_stack(mark); depth--;
    if (!gave && f->ret->k != 'v' && !skip) CRASH(n->line, "%s ends without giving a value back. Use return.", f->name);
    return ret;
}
static Val eval(Node *n) {
    if (++steps > STEPS) fail(RUN_ENDLESS, n->line, "It never stops: a loop goes on forever.");
    bool skip = ignore; ignore = false; Val v = {n->t, 0, 0};
    switch (n->k) {
        case NUM: v.i = n->i; return v;
        case DEC: v.f = n->f; return v;
        case STR: case VAR: case INDEX: case DEREF: case MEMBER: return load(n->t, address(n, false), n);
        case ADDR: v.i = address(n->a, true); return v;
        case CAST: return n->t->k == 's' ? eval(n->a) : cast(eval(n->a), n->t);
        case COMMA: if (!n->post) return eval(n->a); ignore = true; eval(n->a); ignore = false; return eval(n->b);
        case NEG: v = cast(eval(n->a), n->t); if (n->t->k == 'd' || n->t->k == 'f') v.f = -v.f; else v = cast((Val){Long, minus(v.i), 0}, n->t); return v;
        case INV: v = cast(eval(n->a), n->t); return cast((Val){Long, ~v.i, 0}, n->t);
        case NOT: v.i = !truth(eval(n->a)); return v;
        case AND: v.i = truth(eval(n->a)) && truth(eval(n->b)); return v;
        case OR: v.i = truth(eval(n->a)) || truth(eval(n->b)); return v;
        case COND: v = truth(eval(n->c)) ? eval(n->a) : eval(n->b); if (number(n->t)) return cast(v, n->t); v.t = n->t; return v;
        case BIN: { Val a = eval(n->a), b = eval(n->b); return arith(n->op, a, b, n->t, n->line); }
        case INC: { int at = address(n->a, false); Val old = load(n->t, at, n->a), one = {Int, 1, 0}, now = arith(n->i > 0 ? "+" : "-", old, one, n->t, n->line); store(n->t, at, now, n); return n->post ? old : now; }
        case ASSIGN: {
            if (!n->op[0]) { Val b = eval(n->b); int at = address(n->a, false); store(n->t, at, b, n); return n->t->k == 's' ? b : cast(b, n->t); }
            int at = address(n->a, false); Val old = load(n->t, at, n->a), b = eval(n->b), now = cast(arith(n->op, old, b, n->c->t, n->line), n->t); store(n->t, at, now, n); return now; }
        case CALL: ignore = skip; return call_function(n);
        case BUILTIN: return library(n);
    }
    return v;
}
enum { GO, BREAK, CONTINUE, RETURN };
static int run_list(Node *n) { for (; n; n = n->next) { int r = run(n); if (r) return r; } return GO; }
static int run(Node *n) {
    if (++steps > STEPS) fail(RUN_ENDLESS, n->line, "It never stops: a loop goes on forever.");
    int mark = sp, r = GO;
    switch (n->k) {
        case S_EXPR: ignore = true; eval(n->a); ignore = false; return GO;
        case S_DECL: {
            int at = take_stack(n->t->size); (n->v->global ? globals : frame)[n->v->slot] = at;
            if (n->i && (n->t->k == 'a' || n->t->k == 's')) { memset(mem + at, 0, n->t->size); memset(state + at, 2, n->t->size); }
            for (Node *a = n->a; a; a = a->next) {
                if (a->t->k == 'a') { int from = address(a->a, false), len = a->a->t->n < a->t->n ? a->a->t->n : a->t->n; memcpy(mem + at + a->i, mem + from, len); }
                else store(a->t, at + (int)a->i, eval(a->a), n);
            }
            return GO; }
        case S_IF: if (truth(eval(n->c))) r = run(n->a); else if (n->b) r = run(n->b); return r;
        case S_WHILE: while (truth(eval(n->c))) { r = run(n->a); if (r == BREAK) break; if (r == RETURN) return r; } return GO;
        case S_DO: do { r = run(n->a); if (r == BREAK) break; if (r == RETURN) return r; } while (truth(eval(n->c))); return GO;
        case S_FOR:
            if (n->b) run(n->b);
            r = GO; while (!n->c || truth(eval(n->c))) { r = run(n->a); if (r == BREAK || r == RETURN) break; if (n->d) { ignore = true; eval(n->d); ignore = false; } }
            drop_stack(mark); return r == RETURN ? r : GO;
        case S_SWITCH: {
            long long v = cast(eval(n->c), Long).i; Node *go = NULL;
            for (Node *a = n->a->a; a && !go; a = a->next) if (a->k == S_CASE && a->i == v) go = a;
            for (Node *a = n->a->a; a && !go; a = a->next) if (a->k == S_DEFAULT) go = a;
            r = run_list(go); drop_stack(mark); return r == BREAK ? GO : r; }
        case S_BREAK: return BREAK;
        case S_CONTINUE: return CONTINUE;
        case S_RETURN: if (n->a) { ret = eval(n->a); returned = true; } return RETURN;
        case S_BLOCK: r = run_list(n->a); if (!n->post) drop_stack(mark); return r;
    }
    return GO;
}
static bool plain(Node *n) { return n->k == NUM || ((n->k == NEG || n->k == CAST) && plain(n->a)) || (n->k == BIN && plain(n->a) && plain(n->b)); }
static long long constant(void) {                      // a number that is known before the program runs
    Node *n = choose(); if (!plain(n) || !whole(n->t)) BAD(n->line, "This must be a plain whole number, not a variable.");
    return eval(n).i;
}

RunResult run_c(const char *source, const char *typed) {
    memset(&res, 0, sizeof res); memset(state, 0, sizeof state); sp = 64; hp = MEM - 16; nheap = nnodes = ntypes = nvars = nseen = scope = loops = switches = steps = depth = p = 0;
    input = typed ? typed : ""; returned = ignore = false; static int top[SLOTS]; memset(top, 0, sizeof top); frame = globals = top;
    funcs[0] = (Func){.name = "main"}; nfuncs = 1; cur = funcs;
    if (SET_JUMP(stop)) return res;
    Void = new_type('v', 1); Char = new_type('c', 1); Short = new_type('h', 2); Int = new_type('i', 4); Unsigned = new_type('u', 4); Long = new_type('l', 8); Size = new_type('z', 8); Float = new_type('f', 4); Double = new_type('d', 8);
    funcs[0].ret = Int; lex(source);
    Node *first = NULL, **tail = &first; Func *start = NULL;
    while (tok[p].k) { if (is("}")) BAD(line_now(), "There is a } too many."); *tail = item(); tail = &(*tail)->next; }
    for (int i = 1; i < nfuncs; i++) if (!strcmp(funcs[i].name, "main")) start = &funcs[i];
    run_list(first);
    if (start) { Node *n = node(CALL, start->ret, 0, 0); n->fn = start; ignore = true; call_function(n); }
    for (int i = 0; i < nheap; i++) res.leaks += !heap[i].freed;
    return res;
}
