#ifndef TOKEN_H
#define TOKEN_H

/* Shared by the tokenizer and the compiler */
typedef enum {
    TOK_NUMBER, TOK_IDENT, TOK_INT, TOK_REPEATIF, TOK_SHOW,
    TOK_ASSIGN, TOK_ARROW, TOK_TILDE,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_PERCENT,
    TOK_EQ, TOK_NE, TOK_LT, TOK_GT, TOK_LE, TOK_GE,
    TOK_NEWLINE, TOK_EOF,
    TOKEN_TYPES
} TokenType;

typedef struct {
    TokenType type;
    const char *start;  /* the token's text, not null-terminated */
    int length;
    int line;           /* line in the source program */
} Token;

#endif
