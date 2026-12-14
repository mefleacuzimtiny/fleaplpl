#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "semantic.h"

/* Writes a MASM (Irvine32) program. Run analyze() on the tree first. */
void generate(FILE *out, const Node *tree, const Symbols *symbols);

#endif
