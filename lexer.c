#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"

static void lex_error(int line, const char *msg, char c) {
    fprintf(stderr, "line %d: %s '%c'\n", line, msg, c);
    exit(1);
}

static Token make(Lexer *lx, TokenType type, int length) {
    Token t = { type, lx->pos, length, lx->line };
    lx->pos += length;
    return t;
}

Token next_token(Lexer *lx) {
    /* skip spaces and # comments, but keep newlines */
    for (;;) {
        while (*lx->pos == ' ' || *lx->pos == '\t' || *lx->pos == '\r')
            lx->pos++;
        if (*lx->pos != '#') break;
        while (*lx->pos && *lx->pos != '\n') lx->pos++;
    }

    char c = *lx->pos;
    if (c == '\0') return make(lx, TOK_EOF, 0);

    if (c == '\n') {
        Token t = make(lx, TOK_NEWLINE, 1);
        lx->line++;
        return t;
    }

    if (isdigit((unsigned char)c)) {
        int n = 1;
        while (isdigit((unsigned char)lx->pos[n])) n++;
        if (isalpha((unsigned char)lx->pos[n]) || lx->pos[n] == '_')
            lex_error(lx->line, "bad character in number", lx->pos[n]);
        return make(lx, TOK_NUMBER, n);
    }

    if (isalpha((unsigned char)c) || c == '_') {
        int n = 1;
        while (isalnum((unsigned char)lx->pos[n]) || lx->pos[n] == '_') n++;
        if (n == 3 && strncmp(lx->pos, "int", 3) == 0)
            return make(lx, TOK_INT, n);
        if (n == 8 && strncmp(lx->pos, "repeatif", 8) == 0)
            return make(lx, TOK_REPEATIF, n);
        if (n == 4 && strncmp(lx->pos, "show", 4) == 0)
            return make(lx, TOK_SHOW, n);
        return make(lx, TOK_IDENT, n);
    }

    /* two-character operators must be checked first */
    char d = lx->pos[1];
    if (c == ':' && d == '=') return make(lx, TOK_ASSIGN, 2);
    if (c == '=' && d == '>') return make(lx, TOK_ARROW, 2);
    if (c == '=' && d == '=') return make(lx, TOK_EQ, 2);
    if (c == '!' && d == '=') return make(lx, TOK_NE, 2);
    if (c == '<' && d == '=') return make(lx, TOK_LE, 2);
    if (c == '>' && d == '=') return make(lx, TOK_GE, 2);

    switch (c) {
        case '~': return make(lx, TOK_TILDE, 1);
        case '(': return make(lx, TOK_LPAREN, 1);
        case ')': return make(lx, TOK_RPAREN, 1);
        case '{': return make(lx, TOK_LBRACE, 1);
        case '}': return make(lx, TOK_RBRACE, 1);
        case '+': return make(lx, TOK_PLUS, 1);
        case '-': return make(lx, TOK_MINUS, 1);
        case '*': return make(lx, TOK_STAR, 1);
        case '/': return make(lx, TOK_SLASH, 1);
        case '%': return make(lx, TOK_PERCENT, 1);
        case '<': return make(lx, TOK_LT, 1);
        case '>': return make(lx, TOK_GT, 1);
    }

    lex_error(lx->line, "unexpected character", c);
    return make(lx, TOK_EOF, 0); /* never reached */
}
