#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

#define MAX_VARS 256

/* One entry per variable that goes in the .data section */
typedef struct {
    char *slot;          /* name used in the assembly */
    const char *name;    /* name used in the source */
    int depth;           /* how many outer variables of this name it hides */
} Slot;

typedef struct {
    Slot slots[MAX_VARS];
    int count;
} Symbols;

/* Checks every variable use and sets node->slot. Exits on an error. */
void analyze(Node *tree, Symbols *symbols);
void free_symbols(Symbols *symbols);

#endif
