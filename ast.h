#ifndef AST_H
#define AST_H

#include <stddef.h>
#include "token.h"

typedef enum {
    NODE_PROGRAM, NODE_BLOCK, NODE_DECL, NODE_ASSIGN,
    NODE_IF, NODE_BRANCH, NODE_DEFAULT, NODE_REPEATIF, NODE_SHOW,
    NODE_BINARY, NODE_NEGATE, NODE_NUMBER, NODE_VAR
} NodeKind;

typedef struct Node {
    NodeKind kind;
    int line;
    char *text;            /* variable name or operator, else NULL */
    long value;            /* NODE_NUMBER only */
    const char *slot;      /* assembly name, filled in by analyze() */
    struct Node **kids;
    int count, capacity;
} Node;

void *check(void *p);   /* exits if an allocation failed */
Node *new_node(NodeKind kind, Token t);
char *copy_text(Token t);
void add_kid(Node *parent, Node *kid);
void free_tree(Node *n);
void print_tree(const Node *root);

#endif
