/*
 * leaveout.c -- Which statements a C file has whose absence a test should notice: each
 * assignment and each call that stands alone. For tools/leave-out.sh.
 *
 *   leaveout FILE        a line for each: its number, its line in the file, itself
 *   leaveout FILE 7      the file without the 7th: a ; is left
 *   leaveout FILE 7 WHAT the file with WHAT in its place
 *
 * No statement: a declaration with a first value, return, break and their like. One
 * with `leave-out: reason` on its line, or on the line before, is left alone.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOST 400000

typedef struct { const char *at; int length; } Token;

static char sText[MOST + 1];
static const char *sEnd;

static const char *Line_End(const char *p)
{
    while (p < sEnd && *p != '\n') p++;
    return p;
}

/* Over blanks and comments */
static const char *Skip(const char *p)
{
    for (; p < sEnd; p++) {
        if (p[0] == '/' && p[1] == '*') {
            p = strstr(p, "*/");
            if (!p) return sEnd;
            p++;
        } else if (!isspace((unsigned char)*p)) {
            break;
        }
    }
    return p;
}

/* All lines of a #define and the like */
static const char *Skip_Directive(const char *p)
{
    for (p = Line_End(p); p < sEnd && p[-1] == '\\'; p = Line_End(p + 1)) ;
    return p;
}

/* A word or a number, a text in quotes, or one sign */
static Token Next(const char *p)
{
    Token t;
    const char *end = p + 1;

    if (isalnum((unsigned char)*p) || *p == '_') {
        while (isalnum((unsigned char)*end) || *end == '_') end++;
    } else if (*p == '"' || *p == '\'') {
        while (end < sEnd && *end != *p) end += *end == '\\' ? 2 : 1;
        end++;
    }
    t.at = p;
    t.length = p < sEnd ? (int)(end - p) : 0;
    return t;
}

static Token After(Token t) { return Next(Skip(t.at + t.length)); }

static int Is(Token t, const char *word)
{
    return t.length == (int)strlen(word) && !memcmp(t.at, word, (size_t)t.length);
}

static int Is_Word(Token t) { return t.length && (isalpha((unsigned char)*t.at) || *t.at == '_'); }

static int Is_One_Of(Token t, const char *const *word)
{
    for (; *word; word++) if (Is(t, *word)) return 1;
    return 0;
}

/* From an open bracket to behind the one that closes it */
static Token Behind(Token t)
{
    int deep = 0;

    do {
        deep += Is(t, "(") || Is(t, "[") || Is(t, "{");
        deep -= Is(t, ")") || Is(t, "]") || Is(t, "}");
        t = After(t);
    } while (deep > 0 && t.length);
    return t;
}

/* `t` begins a statement: is it an assignment or a call? */
static int Counts(Token t)
{
    static const char *const kOther[] = {
        "return", "break", "continue", "goto", "typedef", "static", "extern", "const", "register",
        "volatile", "struct", "union", "enum", "unsigned", "signed", "short", "long", "int", "char",
        "float", "double", "void", "__asm__", NULL
    };
    Token second;

    if (Is(t, "(") || Is(t, "*") || Is(t, "+") || Is(t, "-")) return 1;
    if (!Is_Word(t) || Is_One_Of(t, kOther)) return 0;
    second = After(t);
    if (Is(second, ":")) return 0;
    while (Is(second, "*")) second = After(second);
    return !Is_Word(second);            /* else a type and a name */
}

static int Left_Alone(const char *at)
{
    static const char kSign[] = "leave-out:";
    const char *from = at, *p, *const end = Line_End(at);
    int lines = 0;

    while (from > sText && lines < 2) lines += *--from == '\n';
    for (p = from; p + sizeof(kSign) - 1 <= end; p++) {
        if (memcmp(p, kSign, sizeof(kSign) - 1)) continue;
        /* on the line before only if nothing else stands there */
        if (Line_End(p) == end) return 1;
        while (p > from && p[-1] != '\n') p--;
        return Skip(p) > Line_End(p);
    }
    return 0;
}

static int Line_Of(const char *at)
{
    const char *p;
    int n = 1;

    for (p = sText; p < at; p++) n += *p == '\n';
    return n;
}

static int sWanted, sSeen;
static const char *sInstead = "";

/* One that counts: named, or, if it is the one, the file without it. */
static void Found(Token from, const char *end)
{
    const char *p;

    if (Left_Alone(from.at)) return;
    sSeen++;
    if (!sWanted) {
        printf("%d %d ", sSeen, Line_Of(from.at));
        for (p = from.at; p < end; p++) putchar(*p == '\n' ? ' ' : *p);
        putchar('\n');
    } else if (sSeen == sWanted) {
        fwrite(sText, 1, (size_t)(from.at - sText), stdout);
        fputs(sInstead, stdout);
        for (p = from.at; p < end; p++) if (*p == '\n') putchar('\n');
        fwrite(end, 1, (size_t)(sEnd - end), stdout);
    }
}

/* What may stand before a statement: if (...), for (...), else, case 3:, a bracket */
static Token Begins(Token t)
{
    static const char *const kHead[] = { "if", "while", "for", "switch", NULL };

    for (;;) {
        if (Is_One_Of(t, kHead)) t = Behind(After(t));
        else if (Is(t, "case")) while (!Is(t, ":") && t.length) t = After(t);
        else if (Is(t, "default") || Is(t, "else") || Is(t, "do") || Is(t, ":")
                 || Is(t, "{") || Is(t, "}")) t = After(t);
        else return t;
    }
}

/* The statements between a function's brackets */
static void Body(Token t, const char *end)
{
    for (t = Begins(t); t.length && t.at < end; t = Begins(t)) {
        const Token from = t;

        if (*t.at == '#') {
            t = Next(Skip(Skip_Directive(t.at)));
            continue;
        }
        while (t.length && !Is(t, ";")) t = Is(t, "(") || Is(t, "[") || Is(t, "{") ? Behind(t) : After(t);
        if (t.at < end && !Is(from, ";") && Counts(from)) Found(from, t.at);
        t = After(t);
    }
}

/* Outside, a { after a ) is a function's */
static void File(void)
{
    Token t = Next(Skip(sText));
    int called = 0;

    while (t.length) {
        if (*t.at == '#') {
            t = Next(Skip(Skip_Directive(t.at)));
            continue;
        }
        if (Is(t, "{")) {
            const Token behind = Behind(t);

            if (called) Body(After(t), behind.length ? behind.at : sEnd);
            t = behind;
            called = 0;
            continue;
        }
        called = Is(t, "(");
        t = called ? Behind(t) : After(t);
    }
}

int main(int many, char **what)
{
    FILE *f = many > 1 ? fopen(what[1], "rb") : NULL;

    if (!f) {
        fprintf(stderr, "leaveout FILE [NUMBER [WHAT]]\n");
        return 2;
    }
    sEnd = sText + fread(sText, 1, MOST, f);
    fclose(f);
    sWanted = many > 2 ? atoi(what[2]) : 0;
    if (many > 3) sInstead = what[3];
    File();
    return sWanted > sSeen;
}
