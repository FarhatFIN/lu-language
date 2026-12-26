#include "lu.h"

static Token *cur(Parser *p) {
    if (p->pos >= p->count) return &p->tokens[p->count - 1];
    return &p->tokens[p->pos];
}
static Token *peek_tok(Parser *p, int off) {
    int idx = p->pos + off;
    if (idx < 0) idx = 0;
    if (idx >= p->count) return &p->tokens[p->count - 1];
    return &p->tokens[idx];
}
static Token *consume(Parser *p) {
    Token *t = cur(p);
    if (p->pos < p->count - 1) p->pos++;
    return t;
}
static bool check(Parser *p, TokenType t) { return cur(p)->type == t; }
static bool match(Parser *p, TokenType t) {
    if (check(p, t)) { consume(p); return true; } return false;
}
static void skip_newlines(Parser *p) {
    while (check(p, TOK_NEWLINE)) consume(p);
}
static Token *expect(Parser *p, TokenType t, const char *ctx) {
    if (!check(p, t)) {

        g_parse_error_count++;
        lu_warn(cur(p)->line, "expected %s near '%s' in %s (skipping)",
                 token_type_name(t), cur(p)->value ? cur(p)->value : "?", ctx);
        return cur(p);
    }
    return consume(p);
}
 
static void opt_newline(Parser *p) { if (check(p, TOK_NEWLINE)) consume(p); }

static ASTNode *parse_statement(Parser *p);
static ASTNode *parse_expr(Parser *p);
static bool is_type_tok(TokenType t);
static char *consume_type(Parser *p);

static ASTNode *parse_primary(Parser *p) {
    skip_newlines(p);
    Token *t = cur(p);
    int line = t->line;

    if (t->type == TOK_INT_LIT) {
        ASTNode *n = node_new(NODE_LITERAL_INT, line);
        n->ival = strtoll(t->value, NULL, 10);
        consume(p); return n;
    }
    if (t->type == TOK_STR_LIT) {
        const char *v = t->value ? t->value : "";
         
        ASTNode *n = node_new(NODE_LITERAL_STR, line);
        n->sval = lu_strdup(v); consume(p); return n;
    }
    if (t->type == TOK_BOOL_LIT) {
        ASTNode *n = node_new(NODE_LITERAL_BOOL, line);
        n->bval = !strcmp(t->value, "true"); consume(p); return n;
    }

    if (t->type == TOK_LPAREN) {
         
        if (is_type_tok(peek_tok(p, 1)->type) && peek_tok(p, 2)->type == TOK_RPAREN) {
            consume(p);  
            char *tname = consume_type(p);
            match(p, TOK_RPAREN);  

            ASTNode *operand = parse_primary(p);
            ASTNode *n = node_new(NODE_EXPR_UNOP, line);
            char op_buf[128];
            snprintf(op_buf, sizeof(op_buf), "(cast:%s)", tname);
            n->op = lu_strdup(op_buf);
            n->type_name = tname;
            node_list_add(&n->children, operand);
            return n;
        }
        consume(p);
        ASTNode *e = parse_expr(p);
        match(p, TOK_RPAREN);
        return e;
    }

    if (t->type == TOK_LBRACKET) {
        consume(p);  
        ASTNode *n = node_new(NODE_EXPR_INDEX, line);  
        n->op = lu_strdup("list");
        while (!check(p, TOK_RBRACKET) && !check(p, TOK_EOF) && !check(p, TOK_NEWLINE)) {
            node_list_add(&n->children, parse_expr(p));
            match(p, TOK_COMMA);
        }
        match(p, TOK_RBRACKET);
        return n;
    }

    if (t->type == TOK_BANG || t->type == TOK_MINUS || t->type == TOK_TILDE) {
        ASTNode *n = node_new(NODE_EXPR_UNOP, line);
        n->op = lu_strdup(t->value); consume(p);
        node_list_add(&n->children, parse_primary(p));
        return n;
    }

    if (t->type == TOK_STAR) {
        consume(p);
        ASTNode *n = node_new(NODE_EXPR_DEREF, line);
        node_list_add(&n->children, parse_primary(p));
        return n;
    }

    if (t->type == TOK_AMP) {
        consume(p);
        ASTNode *n = node_new(NODE_EXPR_REF, line);
        node_list_add(&n->children, parse_primary(p));
        return n;
    }

    if (t->type == TOK_ALLOC) {
        consume(p);
        ASTNode *n = node_new(NODE_ALLOC, line);
        expect(p, TOK_LPAREN, "allocation");
        n->type_name = consume_type(p);
        expect(p, TOK_COMMA, "allocation");
        node_list_add(&n->children, parse_expr(p));
        expect(p, TOK_RPAREN, "allocation");
        return n;
    }

    if (is_type_tok(t->type)) {
        ASTNode *n = node_new(NODE_IDENT, line);
        n->sval = lu_strdup(t->value); consume(p);

        if (check(p, TOK_LPAREN)) {
            ASTNode *call = node_new(NODE_FUNC_CALL, line);
            call->sval = lu_strdup(n->sval);
            ast_free(n);
            consume(p);  
            while (!check(p, TOK_RPAREN) && !check(p, TOK_EOF) && !check(p, TOK_NEWLINE)) {
                node_list_add(&call->children, parse_expr(p));
                match(p, TOK_COMMA);
            }
            match(p, TOK_RPAREN);
            n = call;
        }

        while (check(p, TOK_DOT) || check(p, TOK_PTR_ACCESS) || check(p, TOK_LBRACKET)) {
            if (check(p, TOK_DOT) || check(p, TOK_PTR_ACCESS)) {
                bool ptr = check(p, TOK_PTR_ACCESS);
                consume(p);
                ASTNode *fa = node_new(NODE_EXPR_FIELD, line);
                fa->op = lu_strdup(ptr ? "->" : ".");
                fa->sval = lu_strdup(cur(p)->value); consume(p);
                node_list_add(&fa->children, n);
                n = fa;
            } else {  
                consume(p);
                ASTNode *first = parse_expr(p);
                ASTNode *ia = node_new(NODE_EXPR_INDEX, line);
                node_list_add(&ia->children, n);
                node_list_add(&ia->children, first);
                n = ia;
                match(p, TOK_RBRACKET);
            }
        }
        return n;
    }

    ASTNode *n = node_new(NODE_IDENT, line);
    n->sval = lu_strdup(t->value ? t->value : "?");
    consume(p);
    return n;
}

static int binop_prec(TokenType t) {
    switch (t) {
        case TOK_STAR: case TOK_SLASH: case TOK_PERCENT: return 11;
        case TOK_PLUS: case TOK_MINUS: return 10;
        case TOK_LSHIFT: case TOK_RSHIFT: return 9;
        case TOK_LT: case TOK_LE: case TOK_GT: case TOK_GE: return 8;
        case TOK_EQ: case TOK_NEQ: return 7;
        case TOK_AMP: return 6;
        case TOK_CARET: return 5;
        case TOK_PIPE: return 4;
        case TOK_AND: return 3;
        case TOK_OR: return 2;
        default: return -1;
    }
}

static ASTNode *parse_binop(Parser *p, int min_prec) {
    ASTNode *left = parse_primary(p);
    while (true) {
        int prec = binop_prec(cur(p)->type);
        if (prec < min_prec) break;
        Token *op = consume(p);
        ASTNode *right = parse_binop(p, prec + 1);
        ASTNode *n = node_new(NODE_EXPR_BINOP, op->line);
        n->op = lu_strdup(op->value);
        node_list_add(&n->children, left);
        node_list_add(&n->children, right);
        left = n;
    }
    return left;
}

static ASTNode *parse_expr(Parser *p) {
    return parse_binop(p, 0);
}

static bool is_type_tok(TokenType t) {
    return t == TOK_TYPE_INT  || t == TOK_TYPE_INT64 || t == TOK_TYPE_FLOAT ||
           t == TOK_TYPE_STR  || t == TOK_TYPE_BOOL  || t == TOK_TYPE_BYTE  ||
           t == TOK_TYPE_VOID ||
           t == TOK_IDENT;  
}

static char *consume_type(Parser *p) {

    if (check(p, TOK_PTR)) {
        consume(p);  
        char *inner = consume_type(p);
        char buf[192];
        snprintf(buf, sizeof(buf), "ptr/%s", inner);
        free(inner);
        return lu_strdup(buf);
    }
     
    if (!is_type_tok(cur(p)->type)) {
        lu_error(cur(p)->line, "expected a type in lowered declaration");
        g_parse_error_count++;
        return lu_strdup("int");
    }
    char *s = lu_strdup(cur(p)->value);
    consume(p);
    return s;
}

static void append_token_text(char *buf, size_t cap, const char *text) {
    if (!text || cap == 0) return;
    size_t used = strlen(buf);
    if (used >= cap - 1) return;
    strncat(buf, text, cap - used - 1);
}

static ASTNode *parse_import_like(Parser *p, NodeKind kind, int line) {
    consume(p);  
    ASTNode *n = node_new(kind, line);

    if (check(p, TOK_STR_LIT)) {
        char buf[512];
        const char *sv = cur(p)->value ? cur(p)->value : "";

        if (sv[0] == '<' && sv[strlen(sv) - 1] == '>')
            snprintf(buf, sizeof(buf), "%s", sv);
        else
            snprintf(buf, sizeof(buf), "\"%s\"", sv);
        n->sval = lu_strdup(buf);
        consume(p);
    } else if (check(p, TOK_LT)) {
        char buf[512] = "<";
        consume(p);  
        while (!check(p, TOK_GT) && !check(p, TOK_NEWLINE) && !check(p, TOK_EOF)) {
            append_token_text(buf, sizeof(buf), cur(p)->value);
            consume(p);
        }
        if (check(p, TOK_GT)) {
            append_token_text(buf, sizeof(buf), ">");
            consume(p);
        }
        n->sval = lu_strdup(buf);
    } else if (!check(p, TOK_NEWLINE) && !check(p, TOK_EOF)) {
         
        n->sval = lu_strdup(cur(p)->value ? cur(p)->value : "");
        consume(p);
    } else {
        n->sval = lu_strdup("");
    }

    while (!check(p, TOK_NEWLINE) && !check(p, TOK_EOF)) consume(p);
    return n;
}

static void parse_params(Parser *p, ASTNode *fn) {
    while (!check(p, TOK_RPAREN) && !check(p, TOK_EOF)) {
        skip_newlines(p);
        if (check(p, TOK_RPAREN) || check(p, TOK_EOF)) break;

        int before = p->pos;
        ASTNode *param = node_new(NODE_VAR_DECL, cur(p)->line);

        param->sval = lu_strdup(expect(p, TOK_IDENT, "param name")->value);
        expect(p, TOK_COLON, "param type");
        param->type_name = consume_type(p);
        node_list_add(&fn->children, param);
        match(p, TOK_COMMA);
        if (p->pos == before) consume(p);  
    }
}

static ASTNode *parse_def_func(Parser *p) {
    int line = cur(p)->line;
    consume(p);
    ASTNode *n = node_new(NODE_FUNC_DECL, line);
    if (check(p, TOK_IDENT)) { n->sval = lu_strdup(cur(p)->value); consume(p); }
    match(p, TOK_LPAREN);
    parse_params(p, n);
    match(p, TOK_RPAREN);
     
    if (!check(p, TOK_LBRACE) && !check(p, TOK_NEWLINE) && !check(p, TOK_EOF))
        n->type_name = consume_type(p);
    skip_newlines(p);
    if (match(p, TOK_LBRACE)) {
        ASTNode *body = node_new(NODE_PROGRAM, line);
        skip_newlines(p);
        while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
            skip_newlines(p);
            if (check(p, TOK_RBRACE)) break;
            int pos_before = p->pos;
            ASTNode *s = parse_statement(p);
            if (s) node_list_add(&body->children, s);
            opt_newline(p);
            if (p->pos == pos_before) consume(p);
        }
        match(p, TOK_RBRACE);
        node_list_add(&n->children, body);
    }
    return n;
}

static ASTNode *parse_struct(Parser *p) {
    int line = cur(p)->line;
     
    consume(p);
    ASTNode *n = node_new(NODE_STRUCT_DECL, line);
    n->sval = lu_strdup(cur(p)->value); consume(p);
    skip_newlines(p); match(p, TOK_LBRACE); skip_newlines(p);
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        skip_newlines(p);
        if (check(p, TOK_RBRACE)) break;
        int pos_before = p->pos;

        ASTNode *field = node_new(NODE_VAR_DECL, cur(p)->line);

        field->sval = lu_strdup(expect(p, TOK_IDENT, "field name")->value);
        expect(p, TOK_COLON, "field type");
        field->type_name = consume_type(p);
        int fndims = 0;
        while (match(p, TOK_LBRACKET)) {
            if (fndims == 0) field->op = lu_strdup("array");
            node_list_add(&field->children, parse_expr(p));
            match(p, TOK_RBRACKET);
            fndims++;
        }
        field->ival = fndims;
         
        if (match(p, TOK_ASSIGN)) {
            node_list_add(&field->children, parse_expr(p));
        }
        node_list_add(&n->children, field);
        opt_newline(p);
        if (p->pos == pos_before) consume(p);  
    }
    match(p, TOK_RBRACE);
    return n;
}

static ASTNode *build_lvalue_from_tokens(Parser *p, int start, int end) {
    int n = end - start;
    if (n <= 0) return NULL;
    if (n > 4096) return NULL;
    Token *buf = (Token *)calloc((size_t)n + 1, sizeof(Token));
    if (!buf) return NULL;
    memcpy(buf, p->tokens + start, (size_t)n * sizeof(Token));
    buf[n].type  = TOK_EOF;
    buf[n].value = NULL;
    buf[n].line  = buf[n - 1].line;
    buf[n].col   = 0;

    Parser sub;
    sub.tokens = buf;
    sub.count  = n + 1;
    sub.pos    = 0;

    ASTNode *e = parse_expr(&sub);
    free(buf);
    return e;
}

static ASTNode *parse_assignment_stmt(Parser *p) {
    int line = cur(p)->line;
    int lval_start = p->pos;
    ASTNode *n = node_new(NODE_SET, line);
    n->sval = lu_strdup(cur(p)->value ? cur(p)->value : "_var");
    consume(p);

    while (check(p, TOK_DOT) || check(p, TOK_PTR_ACCESS) || check(p, TOK_LBRACKET)) {
        char extra[256] = "";
        if (check(p, TOK_DOT) || check(p, TOK_PTR_ACCESS)) {
            append_token_text(extra, sizeof(extra), check(p, TOK_PTR_ACCESS) ? "->" : ".");
            consume(p);
            append_token_text(extra, sizeof(extra), cur(p)->value ? cur(p)->value : "field");
            consume(p);
        } else {
            append_token_text(extra, sizeof(extra), "[");
            consume(p);  
             
            int depth = 1;
            char idx[192] = "";
            while (depth > 0 && !check(p, TOK_EOF) && !check(p, TOK_NEWLINE)) {
                if (check(p, TOK_LBRACKET)) depth++;
                else if (check(p, TOK_RBRACKET)) {
                    depth--;
                    if (depth == 0) break;
                }
                if (cur(p)->value) strncat(idx, cur(p)->value, sizeof(idx) - strlen(idx) - 1);
                consume(p);
            }
            append_token_text(extra, sizeof(extra), idx);
            append_token_text(extra, sizeof(extra), "]");
            match(p, TOK_RBRACKET);
        }
        char buf[512];
        snprintf(buf, sizeof(buf), "%s%s", n->sval ? n->sval : "", extra);
        free(n->sval);
        n->sval = lu_strdup(buf);
    }

    n->lhs = build_lvalue_from_tokens(p, lval_start, p->pos);

    expect(p, TOK_ASSIGN, "assignment");
    ASTNode *rhs = parse_expr(p);
    node_list_add(&n->children, rhs);
    return n;
}

static ASTNode *parse_let_decl(Parser *p) {
    int line = cur(p)->line;
    Token *kw = cur(p);
    consume(p);  
    ASTNode *n = node_new(NODE_VAR_DECL, line);

    if (check(p, TOK_IDENT)) {
        n->sval = lu_strdup(cur(p)->value);
        consume(p);
    } else {
        lu_error(line, "'%s' needs a variable name", kw->value ? kw->value : "var");
        g_parse_error_count++;
        n->sval = lu_strdup("_var");
    }

    expect(p, TOK_COLON, "variable type");
    n->type_name = consume_type(p);

    int ndims = 0;
    while (match(p, TOK_LBRACKET)) {
        if (ndims == 0) n->op = lu_strdup("array");
        node_list_add(&n->children, parse_expr(p));
        match(p, TOK_RBRACKET);
        ndims++;
    }
    n->ival = ndims;

    if (ndims == 0 && n->type_name && !strncmp(n->type_name, "ptr/", 4)) {
        char *pointee = lu_strdup(n->type_name + 4);
        free(n->type_name);
        n->type_name = pointee;
        n->kind = NODE_PTR_DECL;
    }

    if (match(p, TOK_ASSIGN)) {
        if (ndims > 0 && match(p, TOK_LBRACE)) {
             
            while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                skip_newlines(p);
                if (check(p, TOK_RBRACE) || check(p, TOK_EOF)) break;
                if (check(p, TOK_LBRACE)) {
                    ASTNode *sub = node_new(NODE_EXPR_INDEX, cur(p)->line);
                    sub->op = lu_strdup("list");
                    consume(p);
                    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                        skip_newlines(p);
                        if (check(p, TOK_RBRACE) || check(p, TOK_EOF)) break;
                        node_list_add(&sub->children, parse_expr(p));
                        match(p, TOK_COMMA);
                    }
                    match(p, TOK_RBRACE);
                    node_list_add(&n->children, sub);
                } else {
                    node_list_add(&n->children, parse_expr(p));
                }
                match(p, TOK_COMMA);
            }
            skip_newlines(p);
            match(p, TOK_RBRACE);
        } else {
            node_list_add(&n->children, parse_expr(p));
        }
    }
    return n;
}

static ASTNode *parse_statement(Parser *p) {
    skip_newlines(p);
    Token *t = cur(p);
    int line = t->line;

    switch (t->type) {
     
    case TOK_INCLUDE:
        return parse_import_like(p, NODE_INCLUDE, line);
    case TOK_STRUCT: return parse_struct(p);
    case TOK_DEL: {
        consume(p);
        ASTNode *n = node_new(NODE_FREE, line);
        node_list_add(&n->children, parse_expr(p)); return n;
    }
    case TOK_MEMSET:
    case TOK_MEMCPY: {
        ASTNode *n = node_new(t->type == TOK_MEMSET ? NODE_MEMSET : NODE_MEMCPY, line);
        consume(p);
        expect(p, TOK_LPAREN, "memory operation");
        for (int i = 0; i < 3; i++) {
            if (i) expect(p, TOK_COMMA, "memory operation");
            node_list_add(&n->children, parse_expr(p));
        }
        expect(p, TOK_RPAREN, "memory operation");
        return n;
    }
    case TOK_IDENT: {
        const char *v = cur(p)->value ? cur(p)->value : "";

        if (!strcmp(v, "fn") && peek_tok(p, 1)->type == TOK_IDENT) {
            return parse_def_func(p);
        }

        if (!strcmp(v, "var") && peek_tok(p, 1)->type == TOK_IDENT)
            return parse_let_decl(p);

        if (!strcmp(v, "if")) {
            consume(p);
            ASTNode *n = node_new(NODE_IF, line);
            node_list_add(&n->children, parse_expr(p));
            skip_newlines(p);
            ASTNode *then_body = node_new(NODE_PROGRAM, line);
            if (match(p, TOK_LBRACE)) {
                while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                    skip_newlines(p);
                    if (check(p, TOK_RBRACE)) break;
                    int pos_before = p->pos;
                    ASTNode *s = parse_statement(p);
                    if (s) node_list_add(&then_body->children, s);
                    opt_newline(p);
                    if (p->pos == pos_before) consume(p);
                }
                match(p, TOK_RBRACE);
            }
            node_list_add(&n->children, then_body);
             
            skip_newlines(p);
            if (check(p, TOK_IDENT) && !strcmp(cur(p)->value, "else")) {
                consume(p);
                skip_newlines(p);

                if (check(p, TOK_IDENT) && !strcmp(cur(p)->value, "if")) {
                    ASTNode *alt = parse_statement(p);
                    if (alt) node_list_add(&n->children, alt);
                    return n;
                }
                ASTNode *else_body = node_new(NODE_PROGRAM, line);
                if (match(p, TOK_LBRACE)) {
                    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                        skip_newlines(p);
                        if (check(p, TOK_RBRACE)) break;
                        int pos_before = p->pos;
                        ASTNode *s = parse_statement(p);
                        if (s) node_list_add(&else_body->children, s);
                        opt_newline(p);
                        if (p->pos == pos_before) consume(p);
                    }
                    match(p, TOK_RBRACE);
                }
                node_list_add(&n->children, else_body);
            }
            return n;
        }

        if (!strcmp(v, "return")) {
            consume(p);
            ASTNode *n = node_new(NODE_RETURN, line);
            TokenType nt = peek_tok(p, 0)->type;
            if (!check(p, TOK_NEWLINE) && !check(p, TOK_EOF) &&
                nt != TOK_RBRACE && nt != TOK_RPAREN && nt != TOK_RBRACKET &&
                nt != TOK_COMMA && nt != TOK_SEMICOLON)
                node_list_add(&n->children, parse_expr(p));
            return n;
        }

        if (!strcmp(v, "while")) {
            consume(p);
            ASTNode *n = node_new(NODE_LOOP_WHILE, line);
            node_list_add(&n->children, parse_expr(p));
            skip_newlines(p);
            if (match(p, TOK_LBRACE)) {
                ASTNode *body = node_new(NODE_PROGRAM, line);
                skip_newlines(p);
                while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                    skip_newlines(p);
                    if (check(p, TOK_RBRACE)) break;
                    int pos_before = p->pos;
                    ASTNode *s = parse_statement(p);
                    if (s) node_list_add(&body->children, s);
                    opt_newline(p);
                    if (p->pos == pos_before) consume(p);
                }
                match(p, TOK_RBRACE);
                node_list_add(&n->children, body);
            }
            return n;
        }

        if (!strcmp(v, "for")) {
            consume(p);
            ASTNode *n = node_new(NODE_LOOP_EACH, line);
             
            ASTNode *item = node_new(NODE_IDENT, line);
            if (check(p, TOK_IDENT)) { item->sval = lu_strdup(cur(p)->value); consume(p); }
            node_list_add(&n->children, item);
             
            if (check(p, TOK_IDENT) && !strcmp(cur(p)->value, "in")) consume(p);
            node_list_add(&n->children, parse_expr(p));
             
            skip_newlines(p);
            if (match(p, TOK_LBRACE)) {
                ASTNode *body = node_new(NODE_PROGRAM, line);
                skip_newlines(p);
                while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                    skip_newlines(p);
                    if (check(p, TOK_RBRACE)) break;
                    int pos_before = p->pos;
                    ASTNode *s = parse_statement(p);
                    if (s) node_list_add(&body->children, s);
                    opt_newline(p);
                    if (p->pos == pos_before) consume(p);
                }
                match(p, TOK_RBRACE);
                node_list_add(&n->children, body);
            }
            return n;
        }

        if (!strcmp(v, "loop") && peek_tok(p, 1)->type != TOK_ASSIGN &&
            peek_tok(p, 1)->type != TOK_COLON) {
            consume(p);
            ASTNode *n = node_new(NODE_LOOP, line);
            node_list_add(&n->children, parse_expr(p));
            skip_newlines(p);
            if (match(p, TOK_LBRACE)) {
                ASTNode *body = node_new(NODE_PROGRAM, line);
                skip_newlines(p);
                while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                    skip_newlines(p);
                    if (check(p, TOK_RBRACE)) break;
                    int pos_before = p->pos;
                    ASTNode *s = parse_statement(p);
                    if (s) node_list_add(&body->children, s);
                    opt_newline(p);
                    if (p->pos == pos_before) consume(p);
                }
                match(p, TOK_RBRACE);
                node_list_add(&n->children, body);
            }
            return n;
        }

        if (!strcmp(v, "break")) {
            consume(p);
            ASTNode *n = node_new(NODE_RETURN, line);
            n->sval = lu_strdup("__break__");
            return n;
        }

        if (!strcmp(v, "continue")) {
            consume(p);
            ASTNode *n = node_new(NODE_RETURN, line);
            n->sval = lu_strdup("__continue__");
            return n;
        }

        if (peek_tok(p, 1)->type == TOK_ASSIGN ||
            peek_tok(p, 1)->type == TOK_DOT ||
            peek_tok(p, 1)->type == TOK_PTR_ACCESS ||
            peek_tok(p, 1)->type == TOK_LBRACKET) {
            int scan = p->pos + 1;
            bool is_assign = false;
            while (scan < p->count && p->tokens[scan].type != TOK_NEWLINE &&
                   p->tokens[scan].type != TOK_EOF) {
                if (p->tokens[scan].type == TOK_ASSIGN) { is_assign = true; break; }
                if (p->tokens[scan].type == TOK_LPAREN) break;
                scan++;
            }
            if (is_assign) return parse_assignment_stmt(p);
        }

        return parse_expr(p);
    }

    default:
         
        consume(p);
        return NULL;
    }
}

ASTNode *parse(Token *tokens, int count) {
    Parser p = { tokens, count, 0 };
    ASTNode *root = node_new(NODE_PROGRAM, 0);
    while (!check(&p, TOK_EOF)) {
        skip_newlines(&p);
        if (check(&p, TOK_EOF)) break;
        int pos_before = p.pos;
        ASTNode *s = parse_statement(&p);
        if (s) node_list_add(&root->children, s);
        opt_newline(&p);
        if (p.pos == pos_before) consume(&p);  
    }
    return root;
}
