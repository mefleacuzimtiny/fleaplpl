#ifndef PARSER_H
#define PARSER_H

#include "ast.h"

/* Builds the tree for a whole program. Exits with a message on a syntax error. */
Node *parse(const Token *tokens);

#endif
