#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantic.h"

/* Variables visible right now, innermost last */
typedef struct {
    const char *name;
    const char *slot;
} Visible;

static Visible visible[MAX_VARS];
static int visible_count;

static void fail(const Node *n, const char *message, const char *name) {
    fprintf(stderr, "line %d: %s '%s'\n", n->line, message, name);
    exit(1);
}

static int same_ignoring_case(const char *a, const char *b) {
    while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b))
        a++, b++;
    return *a == *b;
}

/* Words MASM or Irvine32 already use, so they can't be variable names */
static int is_reserved(const char *name) {
    static const char *words[] = {
        "eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp",
        "ax", "bx", "cx", "dx", "si", "di", "bp", "sp",
        "al", "bl", "cl", "dl", "ah", "bh", "ch", "dh",
        "cs", "ds", "es", "fs", "gs", "ss",
        "add", "sub", "mul", "imul", "div", "idiv", "inc", "dec", "neg",
        "mov", "and", "or", "not", "xor", "shl", "shr", "mod", "cmp", "test",
        "push", "pop", "call", "ret", "jmp", "loop", "lea", "in", "out",
        "int", "str", "c", "pascal", "basic", "fortran", "stdcall", "syscall",
        "name", "title", "page", "end", "proc", "endp", "segment", "ends",
        "byte", "word", "dword", "sbyte", "sword", "sdword", "qword",
        "real4", "real8", "ptr", "offset", "type", "size", "sizeof",
        "length", "lengthof", "this", "high", "low", "width", "mask",
        "addr", "label", "align", "even", "org", "equ", "db", "dw", "dd",
        "eq", "ne", "lt", "gt", "le", "ge", "if", "else", "endif", "while",
        "for", "repeat", "macro", "local", "public", "extern", "proto",
        "invoke", "struct", "union", "record", "option", "comment", "echo",
        "include", "flat", "near", "far", "main", "exit",
        "clrscr", "crlf", "delay", "gotoxy", "writeint", "writedec",
        "writestring", "writechar", "readint", "readchar", "waitmsg",
        "random32", "randomize", "dumpregs", "dumpmem", "handle"
    };
    for (size_t i = 0; i < sizeof words / sizeof *words; i++)
        if (same_ignoring_case(name, words[i])) return 1;
    return 0;
}

static int slot_taken(const Symbols *s, const char *slot) {
    for (int i = 0; i < s->count; i++)
        if (same_ignoring_case(s->slots[i].slot, slot)) return 1;
    return 0;
}

/*
 * Variables in separate blocks never exist at the same time, so they can
 * share a .data entry. A variable that hides an outer one gets "_inner".
 */
static const char *slot_for(Symbols *s, const Node *decl) {
    int depth = 0;
    for (int i = 0; i < visible_count; i++)
        if (strcmp(visible[i].name, decl->text) == 0) depth++;

    for (int i = 0; i < s->count; i++)
        if (s->slots[i].depth == depth &&
            strcmp(s->slots[i].name, decl->text) == 0)
            return s->slots[i].slot;

    if (s->count == MAX_VARS) fail(decl, "too many variables at", decl->text);

    /* room for every suffix we might add */
    char *slot = check(malloc(strlen(decl->text) + 7 * MAX_VARS));
    strcpy(slot, decl->text);
    if (is_reserved(slot)) strcat(slot, "_var");
    for (int i = 0; i < depth; i++) strcat(slot, "_inner");
    while (slot_taken(s, slot)) strcat(slot, "_");

    s->slots[s->count].slot = slot;
    s->slots[s->count].name = decl->text;
    s->slots[s->count].depth = depth;
    s->count++;
    return slot;
}

static const char *lookup(const Node *n) {
    for (int i = visible_count - 1; i >= 0; i--)
        if (strcmp(visible[i].name, n->text) == 0) return visible[i].slot;
    fail(n, "undeclared variable", n->text);
    return NULL; /* never reached */
}

static void visit(Node *n, Symbols *s, int scope_start) {
    if (n->kind == NODE_BLOCK) {
        int outer = visible_count;
        for (int i = 0; i < n->count; i++) visit(n->kids[i], s, outer);
        visible_count = outer;   /* leaving the block */
        return;
    }

    for (int i = 0; i < n->count; i++) visit(n->kids[i], s, scope_start);

    if (n->kind == NODE_DECL) {
        for (int i = scope_start; i < visible_count; i++)
            if (strcmp(visible[i].name, n->text) == 0)
                fail(n, "variable already declared:", n->text);
        if (visible_count == MAX_VARS) fail(n, "too many variables at", n->text);
        n->slot = slot_for(s, n);
        visible[visible_count].name = n->text;
        visible[visible_count].slot = n->slot;
        visible_count++;
    } else if (n->kind == NODE_VAR || n->kind == NODE_ASSIGN) {
        n->slot = lookup(n);
    } else if (n->kind == NODE_BINARY &&
               (n->text[0] == '/' || n->text[0] == '%') &&
               n->kids[1]->kind == NODE_NUMBER && n->kids[1]->value == 0) {
        fail(n, "division by zero in", n->text);
    }
}

void analyze(Node *tree, Symbols *symbols) {
    symbols->count = 0;
    visible_count = 0;
    visit(tree, symbols, 0);
}

void free_symbols(Symbols *symbols) {
    for (int i = 0; i < symbols->count; i++) free(symbols->slots[i].slot);
    symbols->count = 0;
}
