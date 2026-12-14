#ifndef TOKENIO_H
#define TOKENIO_H

#include <stdio.h>
#include "token.h"

/*
 * Token file format, one token per line:
 *
 *     <source line> <TYPE> <text>
 *
 *     1 IDENT x
 *     1 ASSIGN :=
 *     1 NUMBER 10
 *     1 NEWLINE
 *     2 EOF
 *
 * NEWLINE and EOF have no text. EOF must be the last token.
 */

/* Returns the whole file as a string. Exits if it can't be read. */
char *read_file(const char *path);

void write_token(FILE *out, Token t);

/* The tokens point into `text`, so keep it until you are done with them. */
Token *read_tokens(const char *text);

#endif
