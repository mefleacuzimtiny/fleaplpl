#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

void *check(void *p) {
    if (!p) { fprintf(stderr, "out of memory\n"); exit(1); }
    return p;
}

Node *new_node(NodeKind kind, Token t) {
    Node *n = check(calloc(1, sizeof *n));
    n->kind = kind;
    n->line = t.line;
    return n;
}

char *copy_text(Token t) {
    char *s = check(malloc(t.length + 1));
    memcpy(s, t.start, t.length);
    s[t.length] = '\0';
    return s;
}

void add_kid(Node *parent, Node *kid) {
    if (parent->count == parent->capacity) {
        parent->capacity = parent->capacity ? parent->capacity * 2 : 4;
        parent->kids = check(realloc(parent->kids,
                             parent->capacity * sizeof *parent->kids));
    }
    parent->kids[parent->count++] = kid;
}

void free_tree(Node *n) {
    for (int i = 0; i < n->count; i++) free_tree(n->kids[i]);
    free(n->kids);
    free(n->text);
    free(n);
}

/* ---------------- tree printer ---------------- */

/* box-drawing characters written as UTF-8 bytes */
#define TEE    "\xE2\x94\x9C\xE2\x94\x80\xE2\x94\x80 "
#define CORNER "\xE2\x94\x94\xE2\x94\x80\xE2\x94\x80 "
#define PIPE   "\xE2\x94\x82   "
#define BLANK  "    "

static void print_label(const Node *n) {
    switch (n->kind) {
        case NODE_PROGRAM:  printf("Program"); break;
        case NODE_BLOCK:    printf("Block"); break;
        case NODE_DECL:     printf("Declare int '%s'", n->text); break;
        case NODE_ASSIGN:   printf("Assign '%s'", n->text); break;
        case NODE_IF:       printf("If"); break;
        case NODE_BRANCH:   printf("Branch"); break;
        case NODE_DEFAULT:  printf("Default"); break;
        case NODE_REPEATIF: printf("Repeatif"); break;
        case NODE_SHOW:     printf("Show"); break;
        case NODE_BINARY:   printf("Op %s", n->text); break;
        case NODE_NEGATE:   printf("Negate"); break;
        case NODE_NUMBER:   printf("Number %ld", n->value); break;
        case NODE_VAR:      printf("Var '%s'", n->text); break;
    }
    printf("\n");
}

static void print_kids(const Node *n, const char *prefix) {
    for (int i = 0; i < n->count; i++) {
        int last = i == n->count - 1;
        printf("%s%s", prefix, last ? CORNER : TEE);
        print_label(n->kids[i]);

        const char *extra = last ? BLANK : PIPE;
        char *next = check(malloc(strlen(prefix) + strlen(extra) + 1));
        strcpy(next, prefix);
        strcat(next, extra);
        print_kids(n->kids[i], next);
        free(next);
    }
}

void print_tree(const Node *root) {
    print_label(root);
    print_kids(root, "");
}
