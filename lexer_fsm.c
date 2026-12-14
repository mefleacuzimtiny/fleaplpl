/* Table-driven lexer: the rules are data, next_token just follows them */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"

typedef enum {
    STOP,   /* "no arrow": the token is finished */
    START, COMMENT, NUMBER, WORD, COLON, EQUALS, BANG, LESS, GREATER,
    NEWLINE, ASSIGN, ARROW, EQ, NE, LE, GE,
    TILDE, LPAREN, RPAREN, LBRACE, RBRACE,
    PLUS, MINUS, STAR, SLASH, PERCENT,
    BADNUM, BAD,
    STATES  /* how many there are */
} State;

#define DIGITS  "0123456789"
#define LETTERS "abcdefghijklmnopqrstuvwxyz" "ABCDEFGHIJKLMNOPQRSTUVWXYZ" "_"
#define ANY     NULL

/* 1. THE ARROWS: from a state, on any of these characters, go to a state.
      A later line overrides an earlier one. */
static const struct { State from; const char *on; State to; } ARROWS[] = {
    { START,   ANY,     BAD     },
    { START,   " \t\r", START   },
    { START,   "#",     COMMENT },
    { START,   "\n",    NEWLINE },
    { START,   DIGITS,  NUMBER  },
    { START,   LETTERS, WORD    },
    { START,   ":",     COLON   },
    { START,   "=",     EQUALS  },
    { START,   "!",     BANG    },
    { START,   "<",     LESS    },
    { START,   ">",     GREATER },
    { START,   "~",     TILDE   },
    { START,   "(",     LPAREN  },
    { START,   ")",     RPAREN  },
    { START,   "{",     LBRACE  },
    { START,   "}",     RBRACE  },
    { START,   "+",     PLUS    },
    { START,   "-",     MINUS   },
    { START,   "*",     STAR    },
    { START,   "/",     SLASH   },
    { START,   "%",     PERCENT },

    { COMMENT, ANY,     COMMENT },
    { COMMENT, "\n",    NEWLINE },

    { NUMBER,  DIGITS,  NUMBER  },
    { NUMBER,  LETTERS, BADNUM  },

    { WORD,    LETTERS, WORD    },
    { WORD,    DIGITS,  WORD    },

    { COLON,   "=",     ASSIGN  },
    { EQUALS,  ">",     ARROW   },
    { EQUALS,  "=",     EQ      },
    { BANG,    "=",     NE      },
    { LESS,    "=",     LE      },
    { GREATER, "=",     GE      }
};

/* 2. THE RESULTS: what it means to stop in each state */
#define ERROR (-1)

static const int RESULT[STATES] = {
    [STOP]    = ERROR,       [START]   = TOK_EOF,     [COMMENT] = TOK_EOF,
    [NUMBER]  = TOK_NUMBER,  [WORD]    = TOK_IDENT,   [NEWLINE] = TOK_NEWLINE,
    [COLON]   = ERROR,       [EQUALS]  = ERROR,       [BANG]    = ERROR,
    [LESS]    = TOK_LT,      [GREATER] = TOK_GT,      [ASSIGN]  = TOK_ASSIGN,
    [ARROW]   = TOK_ARROW,   [EQ]      = TOK_EQ,      [NE]      = TOK_NE,
    [LE]      = TOK_LE,      [GE]      = TOK_GE,      [TILDE]   = TOK_TILDE,
    [LPAREN]  = TOK_LPAREN,  [RPAREN]  = TOK_RPAREN,  [LBRACE]  = TOK_LBRACE,
    [RBRACE]  = TOK_RBRACE,  [PLUS]    = TOK_PLUS,    [MINUS]   = TOK_MINUS,
    [STAR]    = TOK_STAR,    [SLASH]   = TOK_SLASH,   [PERCENT] = TOK_PERCENT,
    [BADNUM]  = ERROR,       [BAD]     = ERROR
};

/* 3. THE KEYWORDS: words that get their own token type */
static const struct { const char *text; TokenType type; } KEYWORDS[] = {
    { "int", TOK_INT }, { "repeatif", TOK_REPEATIF }, { "show", TOK_SHOW }
};

#define COUNT(a) (sizeof (a) / sizeof (a)[0])

/* next_state[state][character], filled in from ARROWS */
static unsigned char next_state[STATES][256];

static void build_table(void) {
    for (size_t i = 0; i < COUNT(ARROWS); i++)
        for (int c = 1; c < 256; c++)     /* never move past the final '\0' */
            if (ARROWS[i].on == ANY || strchr(ARROWS[i].on, c))
                next_state[ARROWS[i].from][c] = ARROWS[i].to;
}

static void lex_error(int line, State state, char first, char last) {
    fprintf(stderr, "line %d: %s '%c'\n", line,
            state == BADNUM ? "bad character in number" : "unexpected character",
            state == BADNUM ? last : first);
    exit(1);
}

Token next_token(Lexer *lx) {
    static int built = 0;
    if (!built) { build_table(); built = 1; }

    State state = START, next;
    const char *start = lx->pos;

    /* the machine */
    while ((next = next_state[state][(unsigned char)*lx->pos]) != STOP) {
        state = next;
        lx->pos++;
        if (state == START || state == COMMENT) start = lx->pos;  /* skipped */
    }

    if (RESULT[state] == ERROR)
        lex_error(lx->line, state, *start, lx->pos[-1]);

    Token t = { (TokenType)RESULT[state], start, (int)(lx->pos - start), lx->line };

    for (size_t i = 0; i < COUNT(KEYWORDS); i++)
        if (t.length == (int)strlen(KEYWORDS[i].text) &&
            memcmp(start, KEYWORDS[i].text, t.length) == 0)
            t.type = KEYWORDS[i].type;

    lx->line += (state == NEWLINE);
    return t;
}
