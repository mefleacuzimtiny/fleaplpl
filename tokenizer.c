/* Program 1: source file -> token file */
#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"
#include "tokenio.h"

int main(int argc, char **argv) {
    if (argc != 2 && argc != 3) {
        fprintf(stderr, "usage: %s <source file> [tokens.txt]\n", argv[0]);
        return 1;
    }
    const char *output = argc == 3 ? argv[2] : "tokens.txt";

    char *source = read_file(argv[1]);
    FILE *out = fopen(output, "w");
    if (!out) { perror(output); return 1; }

    Lexer lx = { source, 1 };
    Token t;
    do {
        t = next_token(&lx);
        write_token(out, t);
    } while (t.type != TOK_EOF);

    fclose(out);
    free(source);
    printf("Wrote %s\n", output);
    return 0;
}
