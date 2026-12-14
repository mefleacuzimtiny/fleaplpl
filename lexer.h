#ifndef LEXER_H
#define LEXER_H

#include "token.h"

typedef struct {
    const char *pos;
    int line;
} Lexer;

Token next_token(Lexer *lx);

#endif
