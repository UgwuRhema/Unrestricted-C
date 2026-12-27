#define _DEFAULT_SOURCE 1

#ifndef UC_SCANNER_H
#define UC_SCANNER_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <limits.h>
#include "token.h"
#include "../types.h"

struct scnr_t {
	const char *src;
	size_t len;
	size_t pos;
	int line;
	int col;
};

struct token {
	enum tok_kind kind;
	long int_val;
	char *str_val;
	int prim; /*for primitive types*/
	int line;
};

/*error handlers*/
static void __die(struct scnr_t *s, const char *fmt, ...)
{
	va_list ap;
	fprintf(stderr, "ucc: scanner: line %d: ", s ? s->line : 0);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
	abort();
}

int
creat_scnr(struct scnr_t *sc, const char *src)
{
    if (!sc) return -1;
    if (!src || *src == '\0')
        return -1;
    sc->src = strdup(src);
    if (!sc->src) return -1;
    sc->len = strlen(src);
    sc->pos = 0;
    sc->line = 1;
    sc->col = 0;
    return 0;
}

void
dstry_scnr(struct scnr_t* s)
{
    /*reset everything*/
    if (!s) return;
    if (s->src)
        free((void *)s->src);
    s->len = s->pos = s->col = s->line = 0;
}

void
__adv(struct scnr_t *s)
{
    /*simple*/
    if (!s || s->pos >= s->len) return;
    if (s->src[s->pos] == '\n') {
        s->line++;
        s->col = 0;
    } else {
        s->col++;
    }
    s->pos++;
}

char
__pk(struct scnr_t *s)
{
    /*get current*/
    if (!s || s->pos >= s->len) return '\0';
    return s->src[s->pos];
}

static char
__pk2(struct scnr_t *s)
{
    /*lookahead*/
    if (!s || s->pos + 1 >= s->len) return '\0';
    return s->src[s->pos + 1];
}


void /*basically skips spaces and comments*/
__skp_spc(struct scnr_t *s)
{
    if (!s) return;
    for (;;) {
        char c = __pk(s); /*get the current character*/
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            __adv(s); /*skip any form of spaces*/
            continue;
        }
        /*for single line comments*/
        if (c == '/' && __pk2(s) == '/') {
            __adv(s); __adv(s);
            while (__pk(s) != '\0' && __pk(s) != '\n') __adv(s);
            continue;
        }
        /*for multi-line comments*/
        if (c == '/' && __pk2(s) == '*') {
            __adv(s); __adv(s);
            while (__pk(s) != '\0') {
                if (__pk(s) == '*' && __pk2(s) == '/') {
                    __adv(s); __adv(s);
                    break;
                }
                __adv(s);
            }
            continue;
        }
        return;
    }
}

/*helpers*/
static int
__is_alpha(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

static int
__is_alnum(char c)
{
    return __is_alpha(c) || (c >= '0' && c <= '9');
}

static int
__is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static int
__digit_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int
__is_hex(char c)
{
    return __digit_val(c) >= 0;
}

/*just create a token*/
static struct token
__mk(enum tok_kind kind, int line)
{
    struct token t;
    memset(&t, 0, sizeof t);
    t.kind = kind;
    t.line = line;
    return t;
}

/*for keywords, primitive types and identifiers*/
static const struct { const char *w; enum tok_kind kind; int prim; } __prims[] = {
    { "u64", TOK_PRIM_TYPE, U64 }, { "s64", TOK_PRIM_TYPE, S64 },
    { "u32", TOK_PRIM_TYPE, U32 }, { "s32", TOK_PRIM_TYPE, S32 },
    { "u16", TOK_PRIM_TYPE, U16 }, { "s16", TOK_PRIM_TYPE, S16 },
    { "u8",  TOK_PRIM_TYPE, U8  }, { "s8",  TOK_PRIM_TYPE, S8  },
    { "u0",  TOK_PRIM_TYPE, U0  }, { "bit", TOK_PRIM_TYPE, B   },
};

/*current keywords*/
static const struct { const char *w; enum tok_kind kind; } __kws[] = {
    { "return", TOK_RETURN }, { "struct", TOK_STRUCT },
    { "xtern",  TOK_EXTERN }, { "const",  TOK_CONST  },
    { "static", TOK_STATIC },
};

/*to compare the actual keyword*/
static int __word_eq(struct scnr_t *s, size_t start, size_t len, const char *w)
{
    return strlen(w) == len && memcmp(s->src + start, w, len) == 0;
}

struct token
scan_word(struct scnr_t *s)
{
    size_t start = s->pos, len, i;
    struct token t;
    int line = s->line;
    while (__is_alnum(__pk(s))) __adv(s); /*gets a full substring*/
    len = s->pos - start; /*evaluates the size of the given substring*/
    /*if it's a primitive type*/
    for (i = 0; i < sizeof __prims / sizeof __prims[0]; i++) {
        if (__word_eq(s, start, len, __prims[i].w)) {
            t = __mk(TOK_PRIM_TYPE, line);
            t.prim = __prims[i].prim;
            return t;
        }
    }
    /*if its a keyword*/
    for (i = 0; i < sizeof __kws / sizeof __kws[0]; i++) {
        if (__word_eq(s, start, len, __kws[i].w))
            return __mk(__kws[i].kind, line);
    }
    /*base case, it's an identifier*/
    t = __mk(TOK_IDENT, line);
    t.str_val = malloc(len + 1);
    if (!t.str_val) __die(s, "out of memory");
    memcpy(t.str_val, s->src + start, len);
    t.str_val[len] = '\0';
    return t;
}

struct token
scan_number(struct scnr_t *s)
{
    struct token t = __mk(TOK_INT_LIT, s->line);
    long val = 0;
    /*base 16 hex*/
    if (__pk(s) == '0' && (__pk2(s) == 'x' || __pk2(s) == 'X')
        && s->pos + 2 < s->len && __is_hex(s->src[s->pos + 2])) {
        __adv(s); __adv(s); /* 0x */
        while (__is_hex(__pk(s))) {
            int d = __digit_val(__pk(s));
            if (val > (LONG_MAX - d) / 16)
                __die(s, "integer literal too large");
            val = val * 16 + d;
            __adv(s);
        }
    } else { /*base 10 decimals*/
        while (__is_digit(__pk(s))) {
            int d = __digit_val(__pk(s));
            if (val > (LONG_MAX - d) / 10)
                __die(s, "integer literal too large");
            val = val * 10 + d;
            __adv(s);
        }
    }
    t.int_val = val;
    return t;
}

static void __putc_too(struct scnr_t *s, char **buf, size_t *len, size_t *cap, char c)
{
    if (*len + 1 >= *cap) {
        size_t ncap = *cap ? *cap * 2 : 16;
        char *p = realloc(*buf, ncap);
        if (!p) __die(s, "out of memory");
        *buf = p;
        *cap = ncap;
    }
    (*buf)[(*len)++] = c;
    (*buf)[*len] = '\0';
}

struct token
scan_string(struct scnr_t *s)
{
    struct token t = __mk(TOK_STRING_LIT, s->line);
    char *out = NULL;
    size_t len = 0, cap = 0;
    __adv(s); /* opening quote */
    for (;;) {
        char c = __pk(s);
        if (c == '\0' || c == '\n')
            __die(s, "unterminated string literal");
        if (c == '"') {
            __adv(s);
            break;
        }
        if (c != '\\') {
            __putc_too(s, &out, &len, &cap, c);
            __adv(s);
            continue;
        }
        __adv(s); /* backslash */
        c = __pk(s);
        if (c == '\0' || c == '\n')
            __die(s, "unterminated string literal");
        __adv(s);
        switch (c) {
        case 'n':  __putc_too(s, &out, &len, &cap, '\n'); break;
        case 't':  __putc_too(s, &out, &len, &cap, '\t'); break;
        case 'r':  __putc_too(s, &out, &len, &cap, '\r'); break;
        case '\\': __putc_too(s, &out, &len, &cap, '\\'); break;
        case '"':  __putc_too(s, &out, &len, &cap, '"');  break;
        case '\'': __putc_too(s, &out, &len, &cap, '\''); break;
        default:   __die(s, "unknown escape sequence \\%c", c);
        }
    }
    if (!out) {
        out = malloc(1);
        if (!out) __die(s, "out of memory");
        out[0] = '\0';
    }
    t.str_val = out;
    return t;
}

struct token
next_token(struct scnr_t *s)
{
    char c;
    __skp_spc(s);
    c = __pk(s);
    if (c == '\0')
        return __mk(TOK_EOF, s->line);
    if (__is_alpha(c))
        return scan_word(s);
    if (__is_digit(c))
        return scan_number(s);
    if (c == '"')
        return scan_string(s);
    if (strchr(";{}()[],.=+-*/%<>!&|^~?:", c)) {
        struct token t = __mk((enum tok_kind)c, s->line);
        __adv(s);
        return t;
    }
    __die(s, "unknown character '%c'", c);
    return __mk(TOK_EOF, s->line); /* unreachable */
}

#endif /* UC_SCANNER_H */
