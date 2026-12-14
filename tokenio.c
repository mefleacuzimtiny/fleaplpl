#include <stdlib.h>
#include <string.h>
#include "tokenio.h"

/* same order as TokenType */
static const char *NAMES[TOKEN_TYPES] = {
    "NUMBER", "IDENT", "INT", "REPEATIF", "SHOW",
    "ASSIGN", "ARROW", "TILDE",
    "LPAREN", "RPAREN", "LBRACE", "RBRACE",
    "PLUS", "MINUS", "STAR", "SLASH", "PERCENT",
    "EQ", "NE", "LT", "GT", "LE", "GE",
    "NEWLINE", "EOF"
};

char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char *buf = malloc(size + 1);
    if (!buf || fread(buf, 1, size, f) != (size_t)size) {
        fprintf(stderr, "could not read %s\n", path);
        exit(1);
    }
    buf[size] = '\0';
    fclose(f);
    return buf;
}

static int has_text(TokenType type) {
    return type != TOK_NEWLINE && type != TOK_EOF;
}

void write_token(FILE *out, Token t) {
    fprintf(out, "%d %s", t.line, NAMES[t.type]);
    if (has_text(t.type)) fprintf(out, " %.*s", t.length, t.start);
    fputc('\n', out);
}

static void bad_file(int row, const char *message) {
    fprintf(stderr, "token file, line %d: %s\n", row, message);
    exit(1);
}

Token *read_tokens(const char *text) {
    Token *tokens = NULL;
    int count = 0, capacity = 0;

    for (int row = 1; *text; row++) {
        Token t;
        char *after;

        t.line = (int)strtol(text, &after, 10);
        if (after == text || *after != ' ') bad_file(row, "expected a line number");

        const char *name = after + 1;
        int name_length = (int)strcspn(name, " \r\n");
        int type = 0;
        while (type < TOKEN_TYPES &&
               !((int)strlen(NAMES[type]) == name_length &&
                 memcmp(name, NAMES[type], name_length) == 0))
            type++;
        if (type == TOKEN_TYPES) bad_file(row, "unknown token type");
        t.type = (TokenType)type;

        t.start = name + name_length;
        if (*t.start == ' ') t.start++;
        t.length = (int)strcspn(t.start, "\r\n");
        if (has_text(t.type) != (t.length > 0))
            bad_file(row, "token text is missing or unexpected");

        if (count == capacity) {
            capacity = capacity ? capacity * 2 : 128;
            tokens = realloc(tokens, capacity * sizeof *tokens);
            if (!tokens) bad_file(row, "out of memory");
        }
        tokens[count++] = t;

        text = t.start + t.length;
        if (*text == '\r') text++;
        if (*text == '\n') text++;
        if (t.type == TOK_EOF) {
            if (*text) bad_file(row, "tokens found after EOF");
            return tokens;
        }
    }
    fprintf(stderr, "token file has no EOF token (did the tokenizer fail?)\n");
    exit(1);
}
