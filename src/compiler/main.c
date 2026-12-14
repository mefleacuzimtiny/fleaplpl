/* Program 2: token file -> assembly */
#include <stdio.h>
#include <stdlib.h>
#include "parser.h"
#include "semantic.h"
#include "codegen.h"
#include "tokenio.h"

int main(int argc, char **argv) {
    if (argc != 2 && argc != 3) {
        fprintf(stderr, "usage: %s <tokens.txt> [output.asm]\n", argv[0]);
        return 1;
    }
    const char *output = argc == 3 ? argv[2] : "output.asm";
#ifdef _WIN32
    system("chcp 65001 > nul");    /* UTF-8, so the tree lines display correctly */
#endif
    char *text = read_file(argv[1]);
    Token *tokens = read_tokens(text);
    Node *tree = parse(tokens);
    print_tree(tree);

    static Symbols symbols;
    analyze(tree, &symbols);        /* before opening, so errors write nothing */

    FILE *f = fopen(output, "w");
    if (!f) { perror(output); return 1; }
    generate(f, tree, &symbols);
    fclose(f);
    printf("\nWrote %s\n", output);

    free_symbols(&symbols);
    free_tree(tree);
    free(tokens);
    free(text);
    return 0;
}
