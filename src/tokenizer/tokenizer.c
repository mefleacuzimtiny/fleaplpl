/* Program 1: source file -> token file */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "tokenio.h"

/* Asks for a file name. Quotes (added by drag and drop) are removed. */
static char *ask_for_source(void) {
    static char path[1024];
    printf("Source file: ");
    fflush(stdout);
    if (!fgets(path, sizeof path, stdin)) path[0] = '\0';
    path[strcspn(path, "\r\n")] = '\0';

    char *start = path;
    size_t length = strlen(start);
    if (length >= 2 && start[0] == '"' && start[length - 1] == '"') {
        start[length - 1] = '\0';
        start++;
    }
    if (*start == '\0') {
        fprintf(stderr, "no source file given\n");
        exit(1);
    }
    return start;
}

int main(int argc, char **argv) {
    if (argc > 3) {
        fprintf(stderr, "usage: %s [source file] [tokens.txt]\n", argv[0]);
        return 1;
    }
    const char *output = argc == 3 ? argv[2] : "tokens.txt";

    char *source = read_file(argc > 1 ? argv[1] : ask_for_source());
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
