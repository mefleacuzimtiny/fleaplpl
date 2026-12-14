#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

/* ---------------- parser helpers ---------------- */

typedef struct {
    const Token *next;  /* the tokens not yet read */
    Token cur;          /* the token we are looking at */
} Parser;

static void advance(Parser *p) {
    p->cur = *p->next;
    if (p->cur.type != TOK_EOF) p->next++;   /* stay on EOF */
}

static void parse_error(Parser *p, const char *expected) {
    fprintf(stderr, "line %d: expected %s, found ", p->cur.line, expected);
    if (p->cur.type == TOK_NEWLINE)  fprintf(stderr, "end of line\n");
    else if (p->cur.type == TOK_EOF) fprintf(stderr, "end of file\n");
    else fprintf(stderr, "'%.*s'\n", p->cur.length, p->cur.start);
    exit(1);
}

static Token expect(Parser *p, TokenType type, const char *what) {
    if (p->cur.type != type) parse_error(p, what);
    Token t = p->cur;
    advance(p);
    return t;
}

static void skip_newlines(Parser *p) {
    while (p->cur.type == TOK_NEWLINE) advance(p);
}

/* ---------------- expressions ---------------- */

static Node* expression(Parser* p);

static Node* binary(Token op, Node* left, Node* right) {
    Node* n = new_node(NODE_BINARY, op);
    n->text = copy_text(op);
    add_kid(n, left);
    add_kid(n, right);
    return n;
}

/* primary = NUMBER | IDENT | "(" expression ")" */
static Node* primary(Parser* p) {
    Token t = p->cur;
    if (t.type == TOK_NUMBER) {
        Node *n = new_node(NODE_NUMBER, t);
        errno = 0;
        n->value = strtol(t.start, NULL, 10);
        if (errno == ERANGE || n->value > 2147483647L) {
            fprintf(stderr, "line %d: number too large\n", t.line);
            exit(1);
        }
        advance(p);
        return n;
    }
    if (t.type == TOK_IDENT) {
        Node *n = new_node(NODE_VAR, t);
        n->text = copy_text(t);
        advance(p);
        return n;
    }
    if (t.type == TOK_LPAREN) {
        advance(p);
        Node *n = expression(p);
        expect(p, TOK_RPAREN, "')'");
        return n;
    }
    parse_error(p, "a number, variable or '('");
    return NULL; /* never reached */
}

/* unary = "-" unary | primary */
static Node* unary(Parser* p) {
    if (p->cur.type != TOK_MINUS) return primary(p);
    Node *n = new_node(NODE_NEGATE, p->cur);
    advance(p);
    add_kid(n, unary(p));
    return n;
}

/* term = unary { ("*" | "/" | "%") unary } */
static Node* term(Parser* p) {
    Node *left = unary(p);
    while (p->cur.type == TOK_STAR || p->cur.type == TOK_SLASH ||
           p->cur.type == TOK_PERCENT) {
        Token op = p->cur;
        advance(p);
        left = binary(op, left, unary(p));
    }
    return left;
}

/* sum = term { ("+" | "-") term } */
static Node* sum(Parser* p) {
    Node *left = term(p);
    while (p->cur.type == TOK_PLUS || p->cur.type == TOK_MINUS) {
        Token op = p->cur;
        advance(p);
        left = binary(op, left, term(p));
    }
    return left;
}

/* expression = sum [ comparison sum ] */
static Node* expression(Parser* p) {
    Node *left = sum(p);
    TokenType t = p->cur.type;
    if (t == TOK_EQ || t == TOK_NE || t == TOK_LT ||
        t == TOK_GT || t == TOK_LE || t == TOK_GE) {
        Token op = p->cur;
        advance(p);
        left = binary(op, left, sum(p));
    }
    return left;
}

/* ---------------- statements ---------------- */

static Node* statement(Parser* p);

/* Parse statements into `parent` until the `end` token. */
static void statement_list(Parser* p, Node* parent, TokenType end) {
    skip_newlines(p);
    while (p->cur.type != end && p->cur.type != TOK_EOF) {
        add_kid(parent, statement(p));
        if (p->cur.type != end && p->cur.type != TOK_NEWLINE)
            parse_error(p, "end of line");
        skip_newlines(p);
    }
}

/* block = "{" statement_list "}" */
static Node* block(Parser* p) {
    skip_newlines(p);
    Node *n = new_node(NODE_BLOCK, p->cur);
    expect(p, TOK_LBRACE, "'{'");
    statement_list(p, n, TOK_RBRACE);
    expect(p, TOK_RBRACE, "'}'");
    return n;
}

/* if = expr "=>" block { "~" expr "=>" block } [ "~" "=>" block ] */
static Node* if_statement(Parser* p) {
    Node *n = new_node(NODE_IF, p->cur);
    Node *first = new_node(NODE_BRANCH, p->cur);
    add_kid(first, expression(p));
    expect(p, TOK_ARROW, "'=>'");
    add_kid(first, block(p));
    add_kid(n, first);

    for (;;) {
        /* `~` may be on a later line, so look ahead and rewind if absent */
        Parser saved = *p;
        skip_newlines(p);
        if (p->cur.type != TOK_TILDE) { *p = saved; return n; }

        Token tilde = p->cur;
        advance(p);
        if (p->cur.type == TOK_ARROW) {          /* default branch */
            advance(p);
            Node *other = new_node(NODE_DEFAULT, tilde);
            add_kid(other, block(p));
            add_kid(n, other);
            return n;                            /* must be last */
        }
        Node *branch = new_node(NODE_BRANCH, tilde);
        add_kid(branch, expression(p));
        expect(p, TOK_ARROW, "'=>'");
        add_kid(branch, block(p));
        add_kid(n, branch);
    }
}

static Node* statement(Parser* p) {
    if (p->cur.type == TOK_REPEATIF) {
        Node *n = new_node(NODE_REPEATIF, p->cur);
        advance(p);
        add_kid(n, expression(p));
        add_kid(n, block(p));
        return n;
    }

    if (p->cur.type == TOK_SHOW) {
        Node *n = new_node(NODE_SHOW, p->cur);
        advance(p);
        expect(p, TOK_LPAREN, "'('");
        add_kid(n, expression(p));
        expect(p, TOK_RPAREN, "')'");
        return n;
    }

    if (p->cur.type == TOK_TILDE)
        parse_error(p, "a statement ('~' needs a condition before it)");

    if (p->cur.type == TOK_IDENT) {
        Parser ahead = *p;     /* peek at the next two tokens */
        advance(&ahead);
        TokenType second = ahead.cur.type;
        int is_decl = 0;
        if (second == TOK_LPAREN) {
            advance(&ahead);
            is_decl = ahead.cur.type == TOK_INT;
        }

        if (second == TOK_ASSIGN || is_decl) {
            Node *n = new_node(is_decl ? NODE_DECL : NODE_ASSIGN, p->cur);
            n->text = copy_text(p->cur);
            advance(p);
            if (is_decl) {
                expect(p, TOK_LPAREN, "'('");
                expect(p, TOK_INT, "'int'");
                expect(p, TOK_RPAREN, "')'");
            }
            expect(p, TOK_ASSIGN, "':='");
            add_kid(n, expression(p));
            return n;
        }
    }

    /* anything else must be the condition of an if */
    return if_statement(p);
}

Node* parse(const Token* tokens) {
    Parser p = { tokens, tokens[0] };
    advance(&p);
    Node *program = new_node(NODE_PROGRAM, p.cur);
    statement_list(&p, program, TOK_EOF);
    return program;
}
