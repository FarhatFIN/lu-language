#include "lu.h"
#include <limits.h>

static char cur(Lexer *l) {
    return (l->pos < l->len) ? l->src[l->pos] : '\0';
}
static char peek(Lexer *l, int off) {
    return (off >= 0 && off < l->len - l->pos) ? l->src[l->pos + off] : '\0';
}
static void advance(Lexer *l) {
    if (l->pos < l->len) {
        if (l->src[l->pos] == '\n') { l->line++; l->col = 1; }
        else l->col++;
        l->pos++;
    }
}
static bool starts_with(Lexer *l, const char *s) {
    int len = strlen(s);
    if (len > l->len - l->pos) return false;
    return strncmp(l->src + l->pos, s, len) == 0;
}
static void skip_spaces(Lexer *l) {
    while (cur(l) == ' ' || cur(l) == '\t' || cur(l) == '\r') advance(l);
}
static void skip_line(Lexer *l) {
    while (cur(l) && cur(l) != '\n') advance(l);
}

typedef struct { Token *data; int count; int cap; } TokList;
static void tl_add(TokList *tl, Token t) {
    if (tl->count == tl->cap) {
        tl->cap = tl->cap ? tl->cap * 2 : 256;
        Token *grown = realloc(tl->data, sizeof(Token) * tl->cap);
        if (!grown) { fprintf(stderr, "out of memory\n"); exit(1); }
        tl->data = grown;
    }
    tl->data[tl->count++] = t;
}
static Token make_tok(TokenType type, const char *val, int line, int col) {
    Token t; t.type = type; t.value = lu_strdup(val); t.line = line; t.col = col;
    return t;
}

static char *read_word(Lexer *l) {
    int start = l->pos;
    while (cur(l) && (isalnum((unsigned char)cur(l)) || cur(l) == '_' || cur(l) == '.'))
        advance(l);
    int len = l->pos - start;
    char *w = malloc(len + 1);
    if (!w) { fprintf(stderr, "out of memory\n"); exit(1); }
    memcpy(w, l->src + start, len);
    w[len] = '\0';
    return w;
}

static Token source_string(Lexer *l);

/* The frontend emits decimal integers after validating source literals. */
static Token read_number(Lexer *l) {
    int start = l->pos, col = l->col;
    while (isdigit((unsigned char)cur(l))) advance(l);
    size_t len = (size_t)(l->pos - start);
    char *value = malloc(len + 1);
    if (!value) { fprintf(stderr, "out of memory\n"); exit(1); }
    memcpy(value, l->src + start, len);
    value[len] = '\0';
    return (Token){TOK_INT_LIT, value, l->line, col};
}

static TokenType keyword_type(const char *w) {
    if (!strcmp(w, "Alloc")) return TOK_ALLOC;
    if (!strcmp(w, "Del")) return TOK_DEL;
    if (!strcmp(w, "Memset")) return TOK_MEMSET;
    if (!strcmp(w, "Memcpy")) return TOK_MEMCPY;
    if (!strcmp(w, "struct"))    return TOK_STRUCT;
    if (!strcmp(w, "int"))       return TOK_TYPE_INT;
    if (!strcmp(w, "int64"))     return TOK_TYPE_INT64;
    if (!strcmp(w, "float"))     return TOK_TYPE_FLOAT;
    if (!strcmp(w, "str"))       return TOK_TYPE_STR;
    if (!strcmp(w, "bool"))      return TOK_TYPE_BOOL;
    if (!strcmp(w, "byte"))      return TOK_TYPE_BYTE;
    if (!strcmp(w, "void"))      return TOK_TYPE_VOID;
    if (!strcmp(w, "true") || !strcmp(w, "false")) return TOK_BOOL_LIT;
    return TOK_IDENT;
}

Lexer *lexer_new(const char *src) {
    Lexer *l = calloc(1, sizeof(Lexer));
    if (!l) { fprintf(stderr, "out of memory\n"); exit(1); }
    size_t len = strlen(src);
    if (len >= INT_MAX) { fprintf(stderr, "source too large\n"); exit(1); }
    l->src = src; l->len = (int)len; l->line = 1; l->col = 1;
    return l;
}
void lexer_free(Lexer *l) { free(l); }

Token *lexer_tokenize_lowered(Lexer *l, int *out_count) {
    TokList tl = {0};
    while (l->pos < l->len) {
        skip_spaces(l);
        if (l->pos >= l->len) break;

        int line = l->line, col = l->col;
        char c = cur(l);

        if (c == '/' && peek(l, 1) == '/') { skip_line(l); continue; }
        if (c == '/' && peek(l, 1) == '*') {
            advance(l); advance(l);
            while (cur(l) && !(cur(l) == '*' && peek(l, 1) == '/'))
                advance(l);
            if (cur(l) == '*' && peek(l, 1) == '/') { advance(l); advance(l); }
            continue;
        }

        if (c == '\n') { advance(l); tl_add(&tl, make_tok(TOK_NEWLINE, "\n", line, col)); continue; }

        if (c == '"') {
            Token t = source_string(l);
            if (t.type == TOK_ERROR) {
                lu_error(line, "%s", t.value);
                g_parse_error_count++;
            }
            tl_add(&tl, t);
            continue;
        }

        if (isdigit((unsigned char)c)) {
            Token t = read_number(l); t.line = line; t.col = col;
            tl_add(&tl, t); continue;
        }

        if (starts_with(l, "#include")) {
            for (int i = 0; i < 8; i++) advance(l);
            tl_add(&tl, make_tok(TOK_INCLUDE, "#include", line, col));
            continue;
        }

        if (c == '>' && peek(l, 1) == '>') {
            advance(l); advance(l); tl_add(&tl, make_tok(TOK_RSHIFT, ">>", line, col)); continue;
        }
        if (c == '<' && peek(l, 1) == '<') {
            advance(l); advance(l); tl_add(&tl, make_tok(TOK_LSHIFT, "<<", line, col)); continue;
        }
        if (c == '&' && peek(l, 1) == '&') {
            advance(l); advance(l); tl_add(&tl, make_tok(TOK_AND, "&&", line, col)); continue;
        }
        if (c == '|' && peek(l, 1) == '|') {
            advance(l); advance(l); tl_add(&tl, make_tok(TOK_OR, "||", line, col)); continue;
        }
        if (c == '=' && peek(l, 1) == '=') {
            advance(l); advance(l); tl_add(&tl, make_tok(TOK_EQ, "==", line, col)); continue;
        }
        if (c == '!' && peek(l, 1) == '=') {
            advance(l); advance(l); tl_add(&tl, make_tok(TOK_NEQ, "!=", line, col)); continue;
        }
        if (c == '<' && peek(l, 1) == '=') {
            advance(l); advance(l); tl_add(&tl, make_tok(TOK_LE, "<=", line, col)); continue;
        }
        if (c == '>' && peek(l, 1) == '=') {
            advance(l); advance(l); tl_add(&tl, make_tok(TOK_GE, ">=", line, col)); continue;
        }
        if (c == '-' && peek(l, 1) == '>') {

            advance(l); advance(l); tl_add(&tl, make_tok(TOK_PTR_ACCESS, "->", line, col)); continue;
        }
        if (starts_with(l, "ptr/")) {
            advance(l); advance(l); advance(l); advance(l);
            tl_add(&tl, make_tok(TOK_PTR, "ptr/", line, col)); continue;
        }

        if (isalpha((unsigned char)c) || c == '_') {
            char *w = read_word(l);
            TokenType t = keyword_type(w);
            tl_add(&tl, make_tok(t, w, line, col)); free(w); continue;
        }

        {
            char s[2] = {c, '\0'};
            TokenType t = TOK_UNKNOWN;
            switch (c) {
                case '+': t = TOK_PLUS; break;
                case '-': t = TOK_MINUS; break;
                case '*': t = TOK_STAR; break;
                case '/': t = TOK_SLASH; break;
                case '%': t = TOK_PERCENT; break;
                case '&': t = TOK_AMP; break;
                case '|': t = TOK_PIPE; break;
                case '^': t = TOK_CARET; break;
                case '~': t = TOK_TILDE; break;
                case '!': t = TOK_BANG; break;
                case '<': t = TOK_LT; break;
                case '>': t = TOK_GT; break;
                case ':': t = TOK_COLON; break;
                case '.': t = TOK_DOT; break;
                case ',': t = TOK_COMMA; break;
                case ';': t = TOK_SEMICOLON; break;
                case '=': t = TOK_ASSIGN; break;
                case '(': t = TOK_LPAREN; break;
                case ')': t = TOK_RPAREN; break;
                case '{': t = TOK_LBRACE; break;
                case '}': t = TOK_RBRACE; break;
                case '[': t = TOK_LBRACKET; break;
                case ']': t = TOK_RBRACKET; break;
                default: break;
            }
            advance(l);
            tl_add(&tl, make_tok(t, s, line, col)); continue;
        }
    }
    tl_add(&tl, make_tok(TOK_EOF, "", l->line, l->col));
    *out_count = tl.count;
    return tl.data;
}

void tokens_free(Token *toks, int count) {
    for (int i = 0; i < count; i++) free(toks[i].value);
    free(toks);
}

const char *token_type_name(TokenType t) {
    switch (t) {
        case TOK_IF: return "IF";
        case TOK_LOOP: return "LOOP";
        case TOK_IDENT: return "IDENT";
        case TOK_INT_LIT: return "INT";
        case TOK_STR_LIT: return "STR";
        case TOK_BOOL_LIT: return "BOOL";
        case TOK_PTR_ACCESS: return "PTR_ACCESS";
        case TOK_EOF: return "EOF";
        case TOK_INCLUDE: return "INCLUDE";
        case TOK_ELSE: return "ELSE";
        case TOK_SET: return "SET";
        case TOK_DEL: return "DEL";
        case TOK_PTR: return "PTR";
        case TOK_ALLOC: return "ALLOC";
        case TOK_MEMSET: return "MEMSET";
        case TOK_MEMCPY: return "MEMCPY";
        case TOK_CASE: return "CASE";
        case TOK_STRUCT: return "STRUCT";
        case TOK_TYPE_INT: return "TYPE_INT";
        case TOK_TYPE_INT64: return "TYPE_INT64";
        case TOK_TYPE_FLOAT: return "TYPE_FLOAT";
        case TOK_TYPE_STR: return "TYPE_STR";
        case TOK_TYPE_BOOL: return "TYPE_BOOL";
        case TOK_TYPE_BYTE: return "TYPE_BYTE";
        case TOK_TYPE_VOID: return "TYPE_VOID";
        case TOK_PLUS: return "PLUS";
        case TOK_MINUS: return "MINUS";
        case TOK_STAR: return "STAR";
        case TOK_SLASH: return "SLASH";
        case TOK_PERCENT: return "PERCENT";
        case TOK_AMP: return "AMP";
        case TOK_PIPE: return "PIPE";
        case TOK_CARET: return "CARET";
        case TOK_TILDE: return "TILDE";
        case TOK_LSHIFT: return "LSHIFT";
        case TOK_RSHIFT: return "RSHIFT";
        return "URSHIFT";
        case TOK_AND: return "AND";
        case TOK_OR: return "OR";
        case TOK_BANG: return "BANG";
        case TOK_EQ: return "EQ";
        case TOK_NEQ: return "NEQ";
        case TOK_LT: return "LT";
        case TOK_GT: return "GT";
        case TOK_LE: return "LE";
        case TOK_GE: return "GE";
        case TOK_COLON: return "COLON";
        case TOK_ARROW: return "ARROW";
        case TOK_ASSIGN: return "ASSIGN";
        case TOK_DOT: return "DOT";
        case TOK_COMMA: return "COMMA";
        case TOK_SEMICOLON: return "SEMICOLON";
        case TOK_LPAREN: return "LPAREN";
        case TOK_RPAREN: return "RPAREN";
        case TOK_LBRACE: return "LBRACE";
        case TOK_RBRACE: return "RBRACE";
        case TOK_LBRACKET: return "LBRACKET";
        case TOK_RBRACKET: return "RBRACKET";
        case TOK_NEWLINE: return "NEWLINE";
        case TOK_UNKNOWN: return "UNKNOWN";
        case TOK_ERROR: return "ERROR";
        case TOK_INCL: return "INCL";
        case TOK_VID: return "VID";
        case TOK_VAR: return "VAR";
        case TOK_PUB: return "PUB";
        case TOK_FN: return "FN";
        case TOK_WHILE: return "WHILE";
        case TOK_FOR: return "FOR";
        case TOK_MATCH: return "MATCH";
        case TOK_PACK: return "PACK";
        case TOK_RET: return "RET";
        case TOK_BREAK: return "BREAK";
        case TOK_CONTINUE: return "CONTINUE";
        case TOK_IN: return "IN";
        case TOK_PTR_SLASH: return "PTR_SLASH";
        case TOK_DOTDOT: return "DOTDOT";
    }
    return "UNKNOWN";
}

/* Public Lu source, before lowering. */
typedef struct {
    const char *word;
    TokenType type;
} KeywordEntry;
static const KeywordEntry KEYWORD[] = {
    { "incl", TOK_INCL },
    { "vid", TOK_VID },
    { "var", TOK_VAR },
    { "set", TOK_SET },
    { "pub", TOK_PUB },
    { "fn", TOK_FN },
    { "struct", TOK_STRUCT },
    { "if", TOK_IF },
    { "else", TOK_ELSE },
    { "while", TOK_WHILE },
    { "loop", TOK_LOOP },
    { "for", TOK_FOR },
    { "match", TOK_MATCH },
    { "case", TOK_CASE },
    { "pack", TOK_PACK },
    { "Del", TOK_DEL },
    { "ret", TOK_RET },
    { "break", TOK_BREAK },
    { "continue", TOK_CONTINUE },
    { "in", TOK_IN },
    { "true", TOK_BOOL_LIT },
    { "false", TOK_BOOL_LIT }
};
#define NUM_KEYWORDS (int)(sizeof(KEYWORD) / sizeof(KEYWORD[0]))
static TokenType keyword_lookup(const char *start, int length)  {
    for (int i = 0; i < NUM_KEYWORDS; i++) {
        if ((int)strlen(KEYWORD[i].word) == length) {
            if (strncmp(KEYWORD[i].word, start, length) == 0) {
                return KEYWORD[i].type;
            }
        }
    }
    return TOK_IDENT;
}
static bool is_letter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}
static bool is_digit(char c) {
    return (c >= '0' && c <= '9');
}
static bool is_ident_start(char c) {
    return (is_letter(c) || c == '_');
}
static bool is_ident_continue(char c) {
    return (is_letter(c) || is_digit(c) || c == '_');
}
static Token read_ident_or_keyword(Lexer *l) {
    int start = l->pos;
    int line = l->line;
    int col = l->col;
    while (is_ident_continue(cur(l))) { advance(l); }
    int length = l->pos - start;
    TokenType type = keyword_lookup(l->src + start, length);
    char *value = malloc((size_t)length + 1);
    if (!value) { fprintf(stderr, "out of memory\n"); exit(1); }
    memcpy(value, l->src + start, length);
    value[length] = '\0';
    return (Token){type, value, line, col};
}

static Token source_integer(Lexer *l) {
    int line = l->line, col = l->col, base = 10;
    if (cur(l) == '0') {
        char prefix = peek(l, 1);
        if (prefix == 'x' || prefix == 'X') base = 16;
        if (prefix == 'b' || prefix == 'B') base = 2;
        if (base != 10) { advance(l); advance(l); }
    }
    unsigned long long value = 0;
    bool digit_seen = false;
    while (is_ident_continue(cur(l))) {
        char c = cur(l);
        advance(l);
        if (c == '_') {
            if (!digit_seen)
                return make_tok(TOK_ERROR, "invalid integer literal", line, col);
            digit_seen = false;
            continue;
        }
        int digit = is_digit(c) ? c - '0' : tolower((unsigned char)c) - 'a' + 10;
        if (digit < 0 || digit >= base)
            return make_tok(TOK_ERROR, "invalid integer literal", line, col);
        if (value > (ULLONG_MAX - digit) / base)
            return make_tok(TOK_ERROR, "integer literal out of range", line, col);
        value = value * base + digit;
        digit_seen = true;
    }
    if (!digit_seen) return make_tok(TOK_ERROR, "invalid integer literal", line, col);
    char decimal[32];
    snprintf(decimal, sizeof decimal, "%lld", (long long)value);
    return make_tok(TOK_INT_LIT, decimal, line, col);
}

static Token source_string(Lexer *l) {
    int line = l->line, col = l->col;
    const char *end = cur(l) == '"' ? "\"" : "»";
    int width = (int)strlen(end);
    for (int i = 0; i < width; i++) advance(l);
    size_t cap = 64, n = 0;
    char *s = malloc(cap);
    if (!s) { fprintf(stderr, "out of memory\n"); exit(1); }
    while (cur(l)) {
        if (starts_with(l, end)) {
            for (int i = 0; i < width; i++) advance(l);
            s[n] = '\0';
            return (Token){TOK_STR_LIT, s, line, col};
        }
        char c = cur(l);
        advance(l);
        if (c == '\\') {
            if (!cur(l)) break;
            c = cur(l);
            advance(l);
            switch (c) {
                case 'n': c = '\n'; break;
                case 'r': c = '\r'; break;
                case 't': c = '\t'; break;
                case '0': c = '\0'; break;
            }
        }
        if (n + 1 == cap) {
            cap *= 2;
            char *grown = realloc(s, cap);
            if (!grown) { fprintf(stderr, "out of memory\n"); exit(1); }
            s = grown;
        }
        s[n++] = c;
    }
    free(s);
    return make_tok(TOK_ERROR, "unterminated string", line, col);
}

static const KeywordEntry operators[] = {
    {"->", TOK_ARROW}, {"..", TOK_DOTDOT}, {"==", TOK_EQ}, {"!=", TOK_NEQ},
    {"<=", TOK_LE}, {">=", TOK_GE}, {"&&", TOK_AND}, {"||", TOK_OR},
    {"<<", TOK_LSHIFT}, {">>", TOK_RSHIFT},
    {"+", TOK_PLUS}, {"-", TOK_MINUS}, {"*", TOK_STAR}, {"/", TOK_SLASH},
    {"%", TOK_PERCENT}, {"<", TOK_LT}, {">", TOK_GT}, {"=", TOK_ASSIGN},
    {"!", TOK_BANG}, {"&", TOK_AMP}, {"|", TOK_PIPE}, {"^", TOK_CARET},
    {"(", TOK_LPAREN}, {")", TOK_RPAREN}, {"[", TOK_LBRACKET}, {"]", TOK_RBRACKET},
    {"{", TOK_LBRACE}, {"}", TOK_RBRACE}, {",", TOK_COMMA}, {":", TOK_COLON},
    {".", TOK_DOT}
};

static Token source_next(Lexer *l) {
    for (;;) {
        skip_spaces(l);
        int line = l->line, col = l->col;
        char c = cur(l);
        if (!c) return make_tok(TOK_EOF, "", line, col);
        if (c == '\n') { advance(l); continue; }
        if (starts_with(l, "//")) { skip_line(l); continue; }
        if (starts_with(l, "/*")) {
            advance(l); advance(l);
            while (cur(l) && !starts_with(l, "*/")) advance(l);
            if (!cur(l)) return make_tok(TOK_ERROR, "unterminated block comment", line, col);
            advance(l); advance(l);
            continue;
        }
        if (is_ident_start(c)) return read_ident_or_keyword(l);
        if (is_digit(c)) return source_integer(l);
        if (c == '"' || starts_with(l, "«")) return source_string(l);
        for (size_t i = 0; i < sizeof operators / sizeof operators[0]; i++) {
            const char *op = operators[i].word;
            if (!starts_with(l, op)) continue;
            advance(l);
            if (op[1]) advance(l);
            return make_tok(operators[i].type, op, line, col);
        }
        char message[64];
        snprintf(message, sizeof message, "unexpected character '%c'", c);
        advance(l);
        return make_tok(TOK_ERROR, message, line, col);
    }
}

Token *lexer_tokenize(Lexer *l, int *out_count) {
    TokList list = {0};
    if (!l->pos && starts_with(l, "\xef\xbb\xbf")) l->pos = 3;
    for (;;) {
        Token t = source_next(l);
        if (t.type == TOK_SLASH && list.count > 0) {
            const Token *prev = &list.data[list.count - 1];
            if (prev->type == TOK_IDENT && !strcmp(prev->value, "ptr"))
                t.type = TOK_PTR_SLASH;
        }
        tl_add(&list, t);
        if (t.type == TOK_EOF) break;
        if (t.type == TOK_ERROR) {
            tl_add(&list, make_tok(TOK_EOF, "", l->line, l->col));
            break;
        }
    }
    *out_count = list.count;
    return list.data;
}
