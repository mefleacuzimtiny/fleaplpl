#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "codegen.h"

#define OPERAND 300     /* longest operand we build */
#define LABEL 200       /* longest label, including any "_again" endings */
#define MAX_LABELS 1024

static FILE *out;
static int depth;     /* current indentation level */
static const Symbols *variables;
static char labels[MAX_LABELS][LABEL];
static int label_count;

static void indent(void) {
    for (int i = 0; i < depth; i++) fputs("    ", out);
}

static void emit(const char *format, ...) {
    va_list args;
    indent();
    va_start(args, format);
    vfprintf(out, format, args);
    va_end(args);
    fputc('\n', out);
}

/* ---------------- comments: turn an expression back into source ---------- */

static int precedence(const Node *n) {
    if (n->kind == NODE_NEGATE) return 4;
    if (n->kind != NODE_BINARY) return 5;
    if (strchr("*/%", n->text[0])) return 3;
    if (strchr("+-", n->text[0])) return 2;
    return 1;
}

static void source(const Node *n, int needed) {
    int mine = precedence(n);
    if (mine < needed) fputc('(', out);
    switch (n->kind) {
        case NODE_NUMBER: fprintf(out, "%ld", n->value); break;
        case NODE_VAR:    fputs(n->text, out); break;
        case NODE_NEGATE: fputc('-', out); source(n->kids[0], 4); break;
        case NODE_BINARY:
            source(n->kids[0], mine);
            fprintf(out, " %s ", n->text);
            source(n->kids[1], mine + 1);
            break;
        default: break;
    }
    if (mine < needed) fputc(')', out);
}

/* writes "; <before><expression><after>" */
static void comment(const char *before, const Node *e, const char *after) {
    indent();
    fprintf(out, "; %s", before);
    source(e, 0);
    fprintf(out, "%s\n", after);
}

/* ---------------- labels: named after the condition, never numbered ------- */

/* adds text to a label, stopping at 60 characters to keep it readable */
static void append(char *label, const char *text) {
    size_t used = strlen(label);
    if (used < 60) snprintf(label + used, 61 - used, "%s", text);
}

static const char *word(const char *op) {
    static const char *table[][2] = {
        {"==", "_eq_"}, {"!=", "_ne_"}, {"<", "_lt_"}, {">", "_gt_"},
        {"<=", "_le_"}, {">=", "_ge_"}, {"+", "_plus_"}, {"-", "_minus_"},
        {"*", "_times_"}, {"/", "_div_"}, {"%", "_mod_"}
    };
    for (size_t i = 0; i < sizeof table / sizeof *table; i++)
        if (strcmp(op, table[i][0]) == 0) return table[i][1];
    return "_";
}

/* x % 2 == 0  becomes  x_mod_2_eq_0 */
static void describe(const Node *n, char *label) {
    char number[32];
    switch (n->kind) {
        case NODE_NUMBER:
            snprintf(number, sizeof number, "%ld", n->value);
            append(label, number);
            break;
        case NODE_VAR:    append(label, n->text); break;
        case NODE_NEGATE: append(label, "neg_"); describe(n->kids[0], label); break;
        case NODE_BINARY:
            describe(n->kids[0], label);
            append(label, word(n->text));
            describe(n->kids[1], label);
            break;
        default: break;
    }
}

static int same_name(const char *a, const char *b) {
    while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b))
        a++, b++;
    return *a == *b;
}

static int name_used(const char *name) {
    for (int i = 0; i < label_count; i++)
        if (same_name(labels[i], name)) return 1;
    for (int i = 0; i < variables->count; i++)
        if (same_name(variables->slots[i].slot, name)) return 1;
    return 0;
}

/* Returns a new label such as "end_while_x_gt_0" */
static const char *new_label(const char *prefix, const Node *condition) {
    char name[LABEL] = "";
    append(name, prefix);
    describe(condition, name);
    while (name_used(name)) {
        if (strlen(name) + 7 >= LABEL || label_count == MAX_LABELS) break;
        strcat(name, "_again");
    }
    if (name_used(name) || label_count == MAX_LABELS) {
        fprintf(stderr, "line %d: too many similar conditions\n", condition->line);
        exit(1);
    }
    strcpy(labels[label_count], name);
    return labels[label_count++];
}

/* ---------------- expressions: the result ends up in eax ---------------- */

/* Can this be used directly as an operand, without computing anything? */
static int is_constant(const Node *n) {
    return n->kind == NODE_NUMBER ||
           (n->kind == NODE_NEGATE && n->kids[0]->kind == NODE_NUMBER);
}

static int is_simple(const Node *n) {
    return n->kind == NODE_VAR || is_constant(n);
}

static void operand(const Node *n, char *text) {
    if (n->kind == NODE_VAR)         snprintf(text, OPERAND, "%s", n->slot);
    else if (n->kind == NODE_NUMBER) snprintf(text, OPERAND, "%ld", n->value);
    else snprintf(text, OPERAND, "-%ld", n->kids[0]->value);
}

static int is_comparison(const Node *n) {
    return n->kind == NODE_BINARY && precedence(n) == 1;
}

/* The signed jump taken when `left op right` is true (or false) */
static const char *jump(const char *op, int when_true) {
    if (!strcmp(op, "==")) return when_true ? "je " : "jne";
    if (!strcmp(op, "!=")) return when_true ? "jne" : "je ";
    if (!strcmp(op, "<"))  return when_true ? "jl " : "jge";
    if (!strcmp(op, ">=")) return when_true ? "jge" : "jl ";
    if (!strcmp(op, ">"))  return when_true ? "jg " : "jle";
    return when_true ? "jle" : "jg ";
}

static void evaluate(const Node *n);

/* Puts the left side in eax and returns the right side in `right` */
static void load_pair(const Node *n, char *right) {
    evaluate(n->kids[0]);
    if (is_simple(n->kids[1])) {
        operand(n->kids[1], right);
        return;
    }
    emit("push eax");
    evaluate(n->kids[1]);
    emit("mov  ebx, eax");
    emit("pop  eax");
    strcpy(right, "ebx");
}

static void evaluate(const Node *n) {
    char right[OPERAND];

    if (is_simple(n)) {
        operand(n, right);
        emit("mov  eax, %s", right);
        return;
    }
    if (n->kind == NODE_NEGATE) {
        evaluate(n->kids[0]);
        emit("neg  eax");
        return;
    }

    load_pair(n, right);
    switch (n->text[0]) {
        case '+': emit("add  eax, %s", right); break;
        case '-': emit("sub  eax, %s", right); break;
        case '*': emit("imul eax, %s", right); break;
        case '/':
        case '%':
            if (is_constant(n->kids[1])) {       /* idiv needs a register */
                emit("mov  ebx, %s", right);
                strcpy(right, "ebx");
            }
            emit("cdq");                         /* sign-extend into edx */
            emit("idiv %s", right);
            if (n->text[0] == '%') emit("mov  eax, edx");
            break;
        default: {                               /* comparison used as 0/1 */
            const char *done = new_label("true_", n);
            emit("cmp  eax, %s", right);
            emit("mov  eax, 1");                 /* mov keeps the flags */
            emit("%s  %s", jump(n->text, 1), done);
            emit("mov  eax, 0");
            emit("%s:", done);
        }
    }
}

/* ---------------- conditions ---------------- */

/* Compares, then jumps to `target` if the condition is false */
static void jump_if_false(const Node *c, const char *target) {
    char right[OPERAND];

    if (!is_comparison(c)) {                     /* true when not zero */
        if (c->kind == NODE_VAR) {
            emit("cmp  %s, 0", c->slot);
        } else {
            evaluate(c);
            emit("cmp  eax, 0");
        }
        emit("je   %s", target);
        return;
    }

    if (c->kids[0]->kind == NODE_VAR && is_constant(c->kids[1])) {
        operand(c->kids[1], right);
        emit("cmp  %s, %s", c->kids[0]->slot, right);
    } else {
        load_pair(c, right);
        emit("cmp  eax, %s", right);
    }
    emit("%s  %s", jump(c->text, 0), target);
}

/* ---------------- statements ---------------- */

static void statement(const Node *n);

static void body(const Node *block) {
    depth++;
    for (int i = 0; i < block->count; i++) statement(block->kids[i]);
    depth--;
}

/* used for both declarations and assignments */
static void store(const Node *n) {
    const Node *e = n->kids[0];
    char text[OPERAND];

    indent();
    fprintf(out, "; %s%s := ", n->text, n->kind == NODE_DECL ? "(int)" : "");
    source(e, 0);
    fputc('\n', out);

    if (is_constant(e)) {
        operand(e, text);
        emit("mov  %s, %s", n->slot, text);
        return;
    }

    /* x := x + 5  becomes  add x, 5 */
    if (e->kind == NODE_BINARY && (e->text[0] == '+' || e->text[0] == '-') &&
        e->kids[0]->kind == NODE_VAR && e->kids[0]->slot == n->slot &&
        is_constant(e->kids[1])) {
        int plus = e->text[0] == '+';
        operand(e->kids[1], text);
        if (strcmp(text, "1") == 0)
            emit("%s  %s", plus ? "inc" : "dec", n->slot);
        else
            emit("%s  %s, %s", plus ? "add" : "sub", n->slot, text);
        return;
    }

    evaluate(e);
    emit("mov  %s, eax", n->slot);
}

static void if_chain(const Node *n) {
    const Node *first = n->kids[0]->kids[0];
    const char *end = new_label("end_if_", first);
    const char *here = NULL;             /* label of the current branch */

    for (int i = 0; i < n->count; i++) {
        const Node *branch = n->kids[i];
        const char *next = end;          /* where to go if this one fails */

        if (i + 1 < n->count) {
            const Node *following = n->kids[i + 1];
            next = following->kind == NODE_DEFAULT
                 ? new_label("otherwise_", first)
                 : new_label("else_if_", following->kids[0]);
        }
        if (here) emit("%s:", here);

        if (branch->kind == NODE_DEFAULT) {
            depth++;
            emit("; otherwise");
            depth--;
            body(branch->kids[0]);
        } else {
            comment(i == 0 ? "if " : "else if ", branch->kids[0], "");
            jump_if_false(branch->kids[0], next);
            body(branch->kids[1]);
            if (next != end) {           /* skip the remaining branches */
                depth++;
                emit("jmp  %s", end);
                depth--;
            }
        }
        here = next;
    }
    emit("%s:", end);
}

static void loop(const Node *n) {
    const Node *c = n->kids[0];
    const char *start = new_label("while_", c);
    const char *end = new_label("end_while_", c);

    comment("repeatif ", c, "");
    emit("%s:", start);
    depth++;
    jump_if_false(c, end);
    depth--;
    body(n->kids[1]);
    depth++;
    emit("jmp  %s", start);
    depth--;
    emit("%s:", end);
}

static void statement(const Node *n) {
    switch (n->kind) {
        case NODE_DECL:
        case NODE_ASSIGN:   store(n); break;
        case NODE_IF:       if_chain(n); break;
        case NODE_REPEATIF: loop(n); break;
        case NODE_SHOW:
            comment("show(", n->kids[0], ")");
            evaluate(n->kids[0]);
            emit("call WriteInt");
            emit("call Crlf");
            break;
        default: break;
    }
}

void generate(FILE *file, const Node *tree, const Symbols *symbols) {
    out = file;
    depth = 0;
    variables = symbols;
    label_count = 0;

    emit("INCLUDE Irvine32.inc");
    emit("");
    if (symbols->count > 0) {
        emit(".data");
        for (int i = 0; i < symbols->count; i++)
            emit("%s SDWORD ?", symbols->slots[i].slot);
        emit("");
    }
    emit(".code");
    emit("main PROC");
    depth = 1;
    for (int i = 0; i < tree->count; i++) {
        statement(tree->kids[i]);
        emit("");
    }
    emit("exit");
    depth = 0;
    emit("main ENDP");
    emit("END main");
}
