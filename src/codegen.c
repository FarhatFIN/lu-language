#include "lu.h"
#include <stdarg.h>

static void emit(Codegen *cg, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vfprintf(cg->out, fmt, ap);
    va_end(ap);
}
static void indent(Codegen *cg) {
    for (int i = 0; i < cg->indent; i++) emit(cg, "    ");
}
static void iemit(Codegen *cg, const char *fmt, ...) {
    indent(cg);
    va_list ap; va_start(ap, fmt);
    vfprintf(cg->out, fmt, ap);
    va_end(ap);
}

static const char *lu2c(const char *t) {
    if (!t) return "int";
    if (!strcmp(t,"int"))   return "int";
    if (!strcmp(t,"int64")) return "int64_t";
    if (!strcmp(t,"char"))   return "uint8_t";
    if (!strcmp(t,"string")) return "char*";
    if (!strcmp(t,"float")) return "double";
    if (!strcmp(t,"str"))   return "char*";
    if (!strcmp(t,"bool"))  return "bool";
    if (!strcmp(t,"byte"))  return "uint8_t";
    if (!strcmp(t,"void"))  return "void";
    if (!strcmp(t,"auto"))  return "int";
    if (!strncmp(t, "ptr/", 4)) {
        static char pbuf[8][160];
        static int pslot;
        char *out = pbuf[pslot];
        pslot = (pslot + 1) & 7;
        const char *inner = lu2c(t + 4);
        if (!*inner || !strcmp(inner, "void")) return "void*";
        snprintf(out, sizeof(pbuf[0]), "%s*", inner);
        return out;
    }
    return t;
}

static void emit_c_decl(Codegen *cg, const char *t, const char *name) {
    emit(cg, "%s %s", lu2c(t), name ? name : "_v");
}

static Symbol *cg_sym_find(Codegen *cg, const char *name);
static void emit_c_ident(Codegen *cg, const char *name) {
    if (!name || !*name) { emit(cg, "_unknown"); return; }
    const char *dot = strchr(name, '.');
    if (dot && (size_t)(dot - name) < sizeof(((Symbol *)0)->name)) {
        char base[128];
        memcpy(base, name, (size_t)(dot - name));
        base[dot - name] = 0;
        Symbol *sym = cg_sym_find(cg, base);
        if (sym && sym->is_ptr) {
            emit(cg, "%s->%s", base, dot + 1);
            return;
        }
    }
    emit(cg, "%s", name);
}

static void cg_sym_add(Codegen *cg, const char *name, const char *type, bool is_ptr) {
    if (!cg || !name || !*name || cg->syms.count >= SYM_MAX) return;
    for (int i = cg->syms.count - 1; i >= 0; i--) {
        if (!strcmp(cg->syms.entries[i].name, name)) {
            strncpy(cg->syms.entries[i].type, type ? type : "auto", sizeof(cg->syms.entries[i].type) - 1);
            cg->syms.entries[i].is_ptr = is_ptr;
            return;
        }
    }
    Symbol *s = &cg->syms.entries[cg->syms.count++];
    memset(s, 0, sizeof(*s));
    strncpy(s->name, name, sizeof(s->name) - 1);
    strncpy(s->type, type ? type : "auto", sizeof(s->type) - 1);
    s->is_ptr = is_ptr;
}

static Symbol *cg_sym_find(Codegen *cg, const char *name) {
    if (!cg || !name) return NULL;
    for (int i = cg->syms.count - 1; i >= 0; i--)
        if (!strcmp(cg->syms.entries[i].name, name)) return &cg->syms.entries[i];
    return NULL;
}

static void cg_struct_register(Codegen *cg, const char *name, ASTNode *node) {
    if (!cg || !name || cg->struct_count >= STRUCT_REG_MAX) return;

    for (int i = 0; i < cg->struct_count; i++)
        if (!strcmp(cg->structs[i].name, name)) return;
    strncpy(cg->structs[cg->struct_count].name, name, 127);
    cg->structs[cg->struct_count].name[127] = '\0';
    cg->structs[cg->struct_count].node = node;
    cg->struct_count++;
}

static ASTNode *cg_struct_find(Codegen *cg, const char *name) {
    if (!cg || !name) return NULL;
    for (int i = 0; i < cg->struct_count; i++)
        if (!strcmp(cg->structs[i].name, name)) return cg->structs[i].node;
    return NULL;
}

static void emit_c_string_literal(Codegen *cg, const char *v) {
    emit(cg, "\"");
    if (!v) v = "";
    for (const unsigned char *cp = (const unsigned char *)v; *cp; cp++) {
        switch (*cp) {
        case '\n': emit(cg, "\\n"); break;
        case '\t': emit(cg, "\\t"); break;
        case '\r': emit(cg, "\\r"); break;
        case '\\': emit(cg, "\\\\"); break;
        case '"':  emit(cg, "\\\""); break;
        default:
            if (*cp < 32) emit(cg, "\\x%02x", *cp);
            else fputc(*cp, cg->out);
            break;
        }
    }
    emit(cg, "\"");
}

static void gen_node(Codegen *cg, ASTNode *n);
static void gen_expr(Codegen *cg, ASTNode *n);
static void gen_block_body(Codegen *cg, ASTNode *n);

static ASTNode *cg_fn_find(Codegen *cg, const char *name) {
    if (!cg || !name) return NULL;
    for (int i = 0; i < cg->fn_node_count; i++)
        if (!strcmp(cg->fn_names[i], name)) return cg->fn_nodes[i];
    return NULL;
}

static int cg_param_count(ASTNode *fn) {
    int np = 0;
    for (int i = 0; fn && i < fn->children.count; i++) {
        if (fn->children.items[i]->kind == NODE_VAR_DECL) np++;
        else break;
    }
    return np;
}

static void cg_check_arity(Codegen *cg, const char *what, int line, ASTNode *fn, int argc) {
    if (!fn || !what) return;
    int np = cg_param_count(fn);
    if (np != argc)
        lu_error(line, "'%s' expects %d argument(s), got %d", what, np, argc);
}

static const char *cg_struct_field_type(Codegen *cg, const char *cls_name,
                                       const char *field, bool *is_ptr) {
    ASTNode *cls = cg_struct_find(cg, cls_name);
    if (cls) {
        for (int i = 0; i < cls->children.count; i++) {
            ASTNode *c = cls->children.items[i];
            if (c->kind == NODE_VAR_DECL && c->sval && !strcmp(c->sval, field)) {
                if (is_ptr)
                    *is_ptr = (c->op && !strcmp(c->op, "array")) || (int)c->ival > 0;
                return c->type_name ? c->type_name : "auto";
            }
        }
    }
    return NULL;
}

static const char *lu_type_of(Codegen *cg, ASTNode *n, bool *is_ptr) {
    if (is_ptr) *is_ptr = false;
    if (!n) return "auto";
    switch (n->kind) {
    case NODE_LITERAL_INT:
        return "int";
    case NODE_LITERAL_STR:   return "str";
    case NODE_LITERAL_BOOL:  return "bool";

    case NODE_IDENT: {
        const char *name = n->sval ? n->sval : "";
        char base[128];
        const char *rest = NULL;
        const char *dot = strchr(name, '.');
        if (dot && dot != name && dot[1]) {
            size_t bl = (size_t)(dot - name);
            if (bl >= sizeof(base)) bl = sizeof(base) - 1;
            memcpy(base, name, bl); base[bl] = '\0';
            rest = dot + 1;
        } else {
            snprintf(base, sizeof(base), "%s", name);
        }
        Symbol *s = cg_sym_find(cg, base);
        if (!s) return "auto";
        const char *ty = s->type;
        bool ip = s->is_ptr;
        while (rest) {
            const char *next = strchr(rest, '.');
            char field[128];
            size_t fl = next ? (size_t)(next - rest) : strlen(rest);
            if (fl >= sizeof(field)) fl = sizeof(field) - 1;
            memcpy(field, rest, fl); field[fl] = '\0';
            bool fip = false;
            const char *fty = cg_struct_field_type(cg, ty, field, &fip);
            if (!fty) return "auto";
            ty = fty;
            ip = fip;
            rest = next ? next + 1 : NULL;
        }
        if (is_ptr) *is_ptr = ip;
        return ty;
    }

    case NODE_EXPR_FIELD: {
        bool bip = false;
        const char *bty = lu_type_of(cg, n->children.count > 0 ? n->children.items[0] : NULL, &bip);
        if (!bty || !strcmp(bty, "auto")) return "auto";
        const char *fty = cg_struct_field_type(cg, bty, n->sval ? n->sval : "", is_ptr);
        return fty ? fty : "auto";
    }

    case NODE_EXPR_BINOP: {
        const char *op = n->op ? n->op : "";
        if (!strcmp(op, "==") || !strcmp(op, "!=") || !strcmp(op, "<") ||
            !strcmp(op, ">") || !strcmp(op, "<=") || !strcmp(op, ">=") ||
            !strcmp(op, "&&") || !strcmp(op, "||"))
            return "bool";
        ASTNode *l = n->children.count > 0 ? n->children.items[0] : NULL;
        ASTNode *r = n->children.count > 1 ? n->children.items[1] : NULL;
        bool lip = false, rip = false;
        const char *lt = lu_type_of(cg, l, &lip);
        const char *rt = lu_type_of(cg, r, &rip);
        if (!strcmp(lt, "float") || !strcmp(rt, "float")) return "float";
        if (!strcmp(lt, "auto") && !strcmp(rt, "auto")) return "auto";
        return "int";
    }

    case NODE_EXPR_UNOP: {
        const char *op = n->op ? n->op : "";
        if (!strcmp(op, "!")) return "bool";
        return lu_type_of(cg, n->children.count > 0 ? n->children.items[0] : NULL, is_ptr);
    }

    case NODE_EXPR_DEREF: {
        bool cip = false;
        const char *ct = lu_type_of(cg, n->children.count > 0 ? n->children.items[0] : NULL, &cip);
        if (cip) return ct;
        return "auto";
    }

    case NODE_EXPR_REF: {
        bool cip = false;
        const char *ct = lu_type_of(cg, n->children.count > 0 ? n->children.items[0] : NULL, &cip);
        if (strcmp(ct, "auto")) {
            if (is_ptr) *is_ptr = true;
            return ct;
        }
        return "auto";
    }

    case NODE_EXPR_INDEX: {
        if (n->op && !strcmp(n->op, "list"))
            return "auto";
        bool bip = false;
        const char *bty = lu_type_of(cg, n->children.count > 0 ? n->children.items[0] : NULL, &bip);
        if (!strcmp(bty, "str")) return "int";
        return strcmp(bty, "auto") ? bty : "auto";
    }

    case NODE_ALLOC: {
        if (is_ptr) *is_ptr = true;
        return n->type_name ? n->type_name : "auto";
    }

    case NODE_FUNC_CALL: {
        Symbol *s = cg_sym_find(cg, n->sval);
        ASTNode *fn = cg_fn_find(cg, n->sval);
        if (fn) {
            cg_check_arity(cg, n->sval, n->line, fn, n->children.count);
            return fn->type_name ? fn->type_name : "void";
        }
        if (s && s->is_func) return s->type;
        return "auto";
    }

    default: return "auto";
    }
}

static const char *infer_c_type(Codegen *cg, ASTNode *n);

static void gen_array_init_elem(Codegen *cg, ASTNode *e) {
    if (e && e->kind == NODE_EXPR_INDEX && e->op && !strcmp(e->op, "list")) {
        emit(cg, "{");
        for (int i = 0; i < e->children.count; i++) {
            if (i) emit(cg, ", ");
            gen_array_init_elem(cg, e->children.items[i]);
        }
        emit(cg, "}");
        return;
    }
    gen_expr(cg, e);
}

static const char *infer_c_type(Codegen *cg, ASTNode *n) {
    if (!n) return "int";
    switch (n->kind) {
    case NODE_LITERAL_INT:   return "int";
    case NODE_LITERAL_STR:   return "char*";
    case NODE_LITERAL_BOOL:  return "bool";
    case NODE_IDENT: {
        Symbol *s = cg_sym_find(cg, n->sval);
        if (!s) return "int";
        return lu2c(s->type);
    }
    case NODE_EXPR_BINOP: {

        const char *op = n->op ? n->op : "";
        if (!strcmp(op,"==") || !strcmp(op,"!=") || !strcmp(op,"<") ||
            !strcmp(op,">")  || !strcmp(op,"<=") || !strcmp(op,">=") ||
            !strcmp(op,"&&") || !strcmp(op,"||"))
            return "bool";

        const char *lt = infer_c_type(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        const char *rt = infer_c_type(cg, n->children.count > 1 ? n->children.items[1] : NULL);
        if (!strcmp(lt, "double") || !strcmp(rt, "double")) return "double";
        return lt;
    }
    case NODE_FUNC_CALL: {
        Symbol *s = cg_sym_find(cg, n->sval);
        if (s) return lu2c(s->type);
        ASTNode *fn = cg_fn_find(cg, n->sval);
        if (fn) {
            cg_check_arity(cg, n->sval, n->line, fn, n->children.count);
            return lu2c(fn->type_name ? fn->type_name : "void");
        }
        return "int";
    }
    case NODE_EXPR_INDEX:

        if (n->op && !strcmp(n->op, "list")) return "int*";

        return "int";
    default: {

        bool ip = false;
        const char *lt = lu_type_of(cg, n, &ip);
        if (strcmp(lt, "auto") && strcmp(lt, "void")) {
            static char db[128];
            snprintf(db, sizeof(db), "%s%s", lu2c(lt), ip ? "*" : "");
            return db;
        }
        return "int";
    }
    }
}

static void gen_expr(Codegen *cg, ASTNode *n) {
    if (!n) { emit(cg, "0"); return; }
    switch (n->kind) {
    case NODE_LITERAL_INT:

        emit(cg, "%lld", (long long)n->ival);
        break;
    case NODE_LITERAL_BOOL:  emit(cg, "%s", n->bval ? "true" : "false"); break;
    case NODE_LITERAL_STR: {
        const char *v = n->sval ? n->sval : "";

        emit_c_string_literal(cg, v);
        break;
    }
    case NODE_IDENT:
        emit_c_ident(cg, n->sval ? n->sval : "_unknown");
        break;
    case NODE_EXPR_BINOP: {
        bool is_bool_op = n->op && (!strcmp(n->op, "==") ||
            !strcmp(n->op, "!=") || !strcmp(n->op, "<") ||
            !strcmp(n->op, ">") || !strcmp(n->op, "<=") ||
            !strcmp(n->op, ">=") || !strcmp(n->op, "&&") ||
            !strcmp(n->op, "||"));
        if (is_bool_op) emit(cg, "(bool)(");
        emit(cg, "(");
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, " %s ", n->op ? n->op : "+");
        gen_expr(cg, n->children.count > 1 ? n->children.items[1] : NULL);
        emit(cg, ")");
        if (is_bool_op) emit(cg, ")");
    }
        break;
    case NODE_EXPR_UNOP: {
        const char *op = n->op ? n->op : "!";

        if (!strncmp(op, "(cast:", 6)) {
            const char *tname = op + 6;

            char tbuf[64];
            int tlen = (int)strlen(tname);
            if (tlen > 0 && tname[tlen-1] == ')') tlen--;
            if (tlen >= (int)sizeof(tbuf)) tlen = sizeof(tbuf) - 1;
            memcpy(tbuf, tname, tlen);
            tbuf[tlen] = '\0';
            emit(cg, "((%s)(", lu2c(tbuf));
            gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
            emit(cg, "))");
            break;
        }
        if (!strcmp(op, "!")) {
            emit(cg, "(bool)(!");
            gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
            emit(cg, ")");
        } else {
            emit(cg, "%s", op);
            gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        }
        break;
    }
    case NODE_EXPR_FIELD:
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, "%s%s", n->op ? n->op : ".", n->sval ? n->sval : "field");
        break;
    case NODE_EXPR_INDEX:

        if (n->op && !strcmp(n->op, "list")) {

            const char *elem_type = "int";
            if (n->children.count > 0) {
                const char *t = infer_c_type(cg, n->children.items[0]);
                if (!strcmp(t, "char*") || !strcmp(t, "double") || !strcmp(t, "bool"))
                    elem_type = t;
            }
            emit(cg, "((%s[]){", elem_type);
            for (int i = 0; i < n->children.count; i++) {
                if (i) emit(cg, ", ");
                gen_expr(cg, n->children.items[i]);
            }
            if (n->children.count == 0) emit(cg, "0");
            emit(cg, "})");
            break;
        }

        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, "[");
        gen_expr(cg, n->children.count > 1 ? n->children.items[1] : NULL);
        emit(cg, "]");
        break;
    case NODE_EXPR_REF:
        emit(cg, "(&");
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, ")");
        break;
    case NODE_EXPR_DEREF:
        emit(cg, "(*");
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, ")");
        break;
    case NODE_FUNC_CALL: {
        const char *name = n->sval ? n->sval : "fn";
        ASTNode *fn = cg_fn_find(cg, name);
        if (fn) cg_check_arity(cg, name, n->line, fn, n->children.count);

        emit(cg, "%s(", name);
        for (int i = 0; i < n->children.count; i++) {
            if (i) emit(cg, ", ");
            gen_expr(cg, n->children.items[i]);
        }
        emit(cg, ")");
        break;
    }
    case NODE_ALLOC:

        emit(cg, "malloc(sizeof(%s) * (", lu2c(n->type_name));
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, "))");
        break;
    default:
        gen_node(cg, n); break;
    }
}

static void gen_block_body(Codegen *cg, ASTNode *n) {
    for (int i = 0; i < n->children.count; i++)
        gen_node(cg, n->children.items[i]);
}

static int emit_param_list(Codegen *cg, ASTNode *fn) {
    bool first = true;
    int body_start = fn ? fn->children.count : 0;

    for (int i = 0; fn && i < fn->children.count; i++) {
        ASTNode *c = fn->children.items[i];
        if (c->kind == NODE_VAR_DECL) {
            if (!first) emit(cg, ", ");
            emit_c_decl(cg, c->type_name, c->sval ? c->sval : "_p");

            cg_sym_add(cg, c->sval ? c->sval : "_p", c->type_name, false);
            first = false;
            body_start = i + 1;
        } else {
            body_start = i;
            break;
        }
    }

    if (first) emit(cg, "void");
    return body_start;
}

static void emit_function_signature(Codegen *cg, ASTNode *fn, const char *name) {
    emit(cg, "%s %s(", lu2c(fn ? fn->type_name : "void"), name ? name : "_fn");
    emit_param_list(cg, fn);
    emit(cg, ")");
}

static void gen_function_definition_named(Codegen *cg, ASTNode *fn, const char *name) {
    int body_start;
    emit(cg, "\n%s %s(", lu2c(fn ? fn->type_name : "void"), name ? name : "_fn");
    body_start = emit_param_list(cg, fn);
    emit(cg, ") {\n");

    cg->indent++;
    for (int i = body_start; fn && i < fn->children.count; i++)
        gen_node(cg, fn->children.items[i]);
    cg->indent--;
    emit(cg, "}\n");
}

static const char *cg_rename_main(Codegen *cg, ASTNode *n) {
    cg->has_user_main = true;
    snprintf(cg->user_main_ret, sizeof cg->user_main_ret, "%s",
             (n->type_name && *n->type_name) ? n->type_name : "void");
    return "lu_user_main";
}

static void gen_top_level(Codegen *cg, ASTNode *root) {
    for (int i = 0; root && i < root->children.count; i++) {
        ASTNode *n = root->children.items[i];
        if (n->kind == NODE_STRUCT_DECL)
            gen_node(cg, n);
    }

    for (int i = 0; root && i < root->children.count; i++) {
        ASTNode *n = root->children.items[i];
        if (n->kind == NODE_VAR_DECL) {

            const char *t = lu2c(n->type_name);
            int gndims = (int)n->ival;
            bool is_array = (n->op && !strcmp(n->op, "array")) || gndims > 0;
            emit(cg, "static %s %s", t, n->sval ? n->sval : "_g");
            if (is_array && gndims > 0) {

                for (int d = 0; d < gndims && d < n->children.count; d++) {
                    emit(cg, "[");
                    gen_expr(cg, n->children.items[d]);
                    emit(cg, "]");
                }
                if (n->children.count > gndims) {
                    emit(cg, " = {");
                    for (int j = gndims; j < n->children.count; j++) {
                        if (j > gndims) emit(cg, ", ");
                        gen_array_init_elem(cg, n->children.items[j]);
                    }
                    emit(cg, "}");
                }
            } else if (n->children.count > 0 && !is_array) {
                emit(cg, " = ");
                gen_expr(cg, n->children.items[0]);
            }
            emit(cg, ";\n");
            cg_sym_add(cg, n->sval ? n->sval : "_g", n->type_name, false);
        } else if (n->kind == NODE_PTR_DECL) {

            const char *t = lu2c(n->type_name);
            emit(cg, "static %s *%s", t, n->sval ? n->sval : "_g");
            if (n->children.count > 0) {
                emit(cg, " = ");
                gen_expr(cg, n->children.items[0]);
            }
            emit(cg, ";\n");
            cg_sym_add(cg, n->sval ? n->sval : "_g", n->type_name, true);
        }
    }

    emit(cg, "\n/* Lu forward declarations */\n");
    for (int i = 0; root && i < root->children.count; i++) {
        ASTNode *n = root->children.items[i];
        if (n->kind == NODE_FUNC_DECL) {
            const char *fname = n->sval ? n->sval : "_fn";
            if (!strcmp(fname, "main")) fname = cg_rename_main(cg, n);
            emit_function_signature(cg, n, fname);
            emit(cg, ";\n");
        }
    }
    emit(cg, "\n");

    for (int i = 0; root && i < root->children.count; i++) {
        ASTNode *n = root->children.items[i];
        if (n->kind == NODE_FUNC_DECL) {
            const char *fname = n->sval ? n->sval : "_fn";
            if (!strcmp(fname, "main")) fname = cg_rename_main(cg, n);
            gen_function_definition_named(cg, n, fname);
        }
    }

}

static void gen_node(Codegen *cg, ASTNode *n) {
    if (!n) return;

    switch (n->kind) {

    case NODE_PROGRAM:
        for (int i = 0; i < n->children.count; i++)
            gen_node(cg, n->children.items[i]);
        return;

    case NODE_VAR_DECL: {

        cg_sym_add(cg, n->sval ? n->sval : "_var", n->type_name, false);
        indent(cg);
        emit_c_decl(cg, n->type_name, n->sval ? n->sval : "_var");
        int ndims = (int)n->ival;
        bool is_array = (n->op && !strcmp(n->op, "array")) || ndims > 0;
        bool zero_vla = false;
        if (is_array && ndims > 0) {
            int n_init = n->children.count - ndims;
            bool has_init = n_init > 0;

            for (int d = 0; d < ndims; d++) {
                ASTNode *dim = n->children.items[d];
                bool literal = dim && dim->kind == NODE_LITERAL_INT;
                if (has_init && !literal && d == 0) {
                    emit(cg, "[]");
                } else {
                    emit(cg, "[");
                    gen_expr(cg, dim);
                    emit(cg, "]");
                }
            }
            if (has_init) {
                emit(cg, " = {");
                for (int i = ndims; i < n->children.count; i++) {
                    if (i > ndims) emit(cg, ", ");
                    gen_array_init_elem(cg, n->children.items[i]);
                }
                emit(cg, "}");
            } else {

                bool fixed_size = true;
                for (int d = 0; d < ndims; d++) {
                    ASTNode *dim = d < n->children.count ? n->children.items[d] : NULL;
                    if (!dim || dim->kind != NODE_LITERAL_INT) fixed_size = false;
                }
                if (fixed_size) emit(cg, " = {0}");
                else zero_vla = true;
            }
        } else if (n->children.count > 0 && !is_array) {

            emit(cg, " = ");
            gen_expr(cg, n->children.items[0]);
        } else {

            emit(cg, " = {0}");
        }
        emit(cg, ";\n");
        if (zero_vla)
            iemit(cg, "memset(%s, 0, sizeof(%s));\n",
                  n->sval ? n->sval : "_var", n->sval ? n->sval : "_var");

        return;
    }

    case NODE_PTR_DECL: {
        cg_sym_add(cg, n->sval ? n->sval : "_ptr", n->type_name, true);
        iemit(cg, "%s *%s", lu2c(n->type_name), n->sval ? n->sval : "_ptr");
        if (n->children.count > 0) { emit(cg, " = "); gen_expr(cg, n->children.items[0]); }
        else emit(cg, " = NULL");
        emit(cg, ";\n");
        return;
    }

    case NODE_IF: {
        iemit(cg, "if (");
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, ") {\n");
        cg->indent++;
        if (n->children.count > 1) gen_block_body(cg, n->children.items[1]);
        cg->indent--;
        iemit(cg, "}");
        if (n->children.count > 2) {
            ASTNode *alt = n->children.items[2];
            if (alt->kind == NODE_IF) {
                emit(cg, " else ");
                cg->indent++; gen_node(cg, alt); cg->indent--;
                return;
            } else {
                emit(cg, " else {\n");
                cg->indent++;
                gen_block_body(cg, alt);
                cg->indent--;
                iemit(cg, "}\n");
                return;
            }
        }
        emit(cg, "\n");
        return;
    }

    case NODE_LOOP: {
        int li = cg->label_counter++;
        iemit(cg, "for (int _i%d = 0; _i%d < ", li, li);
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, "; _i%d++) {\n", li);
        cg->indent++;
        if (n->children.count > 1) gen_block_body(cg, n->children.items[1]);
        cg->indent--;
        iemit(cg, "}\n");
        return;
    }
    case NODE_LOOP_WHILE: {
        iemit(cg, "while (");
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, ") {\n");
        cg->indent++;
        if (n->children.count > 1) gen_block_body(cg, n->children.items[1]);
        cg->indent--;
        iemit(cg, "}\n");
        return;
    }
    case NODE_LOOP_EACH: {
        ASTNode *item = n->children.count > 0 ? n->children.items[0] : NULL;
        ASTNode *list = n->children.count > 1 ? n->children.items[1] : NULL;
        int li = cg->label_counter++;

        if (list && list->kind == NODE_FUNC_CALL && list->sval &&
            !strcmp(list->sval, "range")) {
            ASTNode *arg = list->children.count > 0 ? list->children.items[0] : NULL;
            iemit(cg, "for (int %s = 0; %s < (int)(", item ? item->sval : "_i",
                  item ? item->sval : "_i");
            gen_expr(cg, arg);
            emit(cg, "); %s++) {\n", item ? item->sval : "_i");

            if (item && item->sval) cg_sym_add(cg, item->sval, "int", false);
            cg->indent++;
            if (n->children.count > 2) gen_block_body(cg, n->children.items[2]);
            cg->indent--;
            iemit(cg, "}\n");
            return;
        }

        bool is_list_literal = (list && list->kind == NODE_EXPR_INDEX &&
                                list->op && !strcmp(list->op, "list"));

        ASTNode *element = is_list_literal && list->children.count > 0
                         ? list->children.items[0] : list;
        bool element_is_ptr = false;
        const char *element_type = lu_type_of(cg, element, &element_is_ptr);
        if (item && item->sval)
            cg_sym_add(cg, item->sval, element_type, element_is_ptr);
        if (is_list_literal) {

            const char *elem_type = "int";
            if (list->children.count > 0) {
                const char *t = infer_c_type(cg, list->children.items[0]);
                if (!strcmp(t, "char*")) elem_type = "char*";
                else if (!strcmp(t, "double")) elem_type = "double";
                else if (!strcmp(t, "bool")) elem_type = "bool";
                else elem_type = "int";
            }
            iemit(cg, "{ %s _tmp%d[] = {", elem_type, li);
            for (int i = 0; i < list->children.count; i++) {
                if (i) emit(cg, ", ");
                gen_expr(cg, list->children.items[i]);
            }
            if (list->children.count == 0) emit(cg, "0");
            emit(cg, "};\n");
            iemit(cg, "for (int _ei%d = 0; _ei%d < (int)(sizeof(_tmp%d)/sizeof(_tmp%d[0])); _ei%d++) {\n",
                  li, li, li, li, li);
            cg->indent++;
            iemit(cg, "%s %s = _tmp%d[_ei%d];\n", elem_type, item ? item->sval : "_item", li, li);
            if (n->children.count > 2) gen_block_body(cg, n->children.items[2]);
            cg->indent--;
            iemit(cg, "}\n");
            iemit(cg, "}\n");
        } else {
            iemit(cg, "for (int _ei%d = 0; _ei%d < (int)(sizeof(", li, li);
            gen_expr(cg, list);
            emit(cg, ")/sizeof(*(");
            gen_expr(cg, list);
            emit(cg, "))); _ei%d++) {\n", li);
            cg->indent++;
            iemit(cg, "__typeof__(*(");
            gen_expr(cg, list);
            emit(cg, ")) %s = (", item ? item->sval : "_item");
            gen_expr(cg, list);
            emit(cg, ")[_ei%d];\n", li);
            if (n->children.count > 2) gen_block_body(cg, n->children.items[2]);
            cg->indent--;
            iemit(cg, "}\n");
        }
        return;
    }

    case NODE_SET: {
        indent(cg);
        emit_c_ident(cg, n->sval ? n->sval : "_var");
        emit(cg, " = ");
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, ";\n");
        return;
    }

    case NODE_RETURN:
        if (n->sval && !strcmp(n->sval, "__break__")) {
            iemit(cg, "break;\n");
            return;
        }
        if (n->sval && !strcmp(n->sval, "__continue__")) {
            iemit(cg, "continue;\n");
            return;
        }
        if (n->children.count == 0) {
            iemit(cg, "return;\n");
            return;
        }
        iemit(cg, "return ");
        gen_expr(cg, n->children.items[0]);
        emit(cg, ";\n");
        return;

    case NODE_FUNC_CALL:
        iemit(cg, "");
        gen_expr(cg, n);
        emit(cg, ";\n");
        return;

    case NODE_FREE:
        iemit(cg, "free(");
        gen_expr(cg, n->children.count > 0 ? n->children.items[0] : NULL);
        emit(cg, ");\n");
        return;
    case NODE_MEMSET:
        iemit(cg, "memset(");
        for (int i = 0; i < n->children.count; i++) {
            if (i) emit(cg, ", ");
            gen_expr(cg, n->children.items[i]);
        }
        emit(cg, ");\n");
        return;
    case NODE_MEMCPY:
        iemit(cg, "memcpy(");
        for (int i = 0; i < n->children.count; i++) {
            if (i) emit(cg, ", ");
            gen_expr(cg, n->children.items[i]);
        }
        emit(cg, ");\n");
        return;

    case NODE_STRUCT_DECL: {
        emit(cg, "\ntypedef struct {\n");
        cg->indent++;
        for (int i = 0; i < n->children.count; i++) {
            ASTNode *f = n->children.items[i];
            if (f->kind != NODE_VAR_DECL) continue;
            int fndims = (int)f->ival;
            bool is_array = (f->op && !strcmp(f->op, "array")) || fndims > 0;
            if (is_array && fndims > 0) {
                iemit(cg, "%s %s", lu2c(f->type_name), f->sval ? f->sval : "_f");
                for (int d = 0; d < fndims && d < f->children.count; d++) {
                    emit(cg, "[");
                    gen_expr(cg, f->children.items[d]);
                    emit(cg, "]");
                }
                emit(cg, ";\n");
            } else {
                iemit(cg, "%s %s;\n", lu2c(f->type_name), f->sval ? f->sval : "_f");
            }
        }
        cg->indent--;
        emit(cg, "} %s;\n", n->sval ? n->sval : "_struct");
        return;
    }

    default:
        iemit(cg, "/* unhandled node kind %d */\n", n->kind);
        return;
    }
}

static void emit_runtime(Codegen *cg) {
    fputs("#include <stdlib.h>\n"
          "#include <string.h>\n"
          "#include <stdint.h>\n"
          "#include <stdbool.h>\n"
          "extern long syscall(long number, ...);\n\n", cg->out);
}

static void collect_functions(Codegen *cg, ASTNode *node) {
    if (!node) return;
    if ((node->kind == NODE_FUNC_DECL) && node->sval) {
        cg_sym_add(cg, node->sval, node->type_name ? node->type_name : "void", false);

        if (cg->fn_node_count < 512) {
            bool dup = false;
            for (int i = 0; i < cg->fn_node_count; i++)
                if (!strcmp(cg->fn_names[i], node->sval)) { dup = true; break; }
            if (!dup) {
                cg->fn_nodes[cg->fn_node_count] = node;
                snprintf(cg->fn_names[cg->fn_node_count], 128, "%s", node->sval);
                cg->fn_node_count++;
            }
        }
    }
    if (node->kind == NODE_STRUCT_DECL) cg_struct_register(cg, node->sval, node);
    for (int i = 0; i < node->children.count; i++)
        collect_functions(cg, node->children.items[i]);
}
void codegen_run(ASTNode *root, FILE *out, int opt_level, bool debug) {
    Codegen cg = {0};
    cg.out        = out;
    cg.opt_level  = opt_level;
    if (has_tensor_import(root)) {
        size_t count;
        const LibraryFunction *api = tensor_api(&count);
        for (size_t i = 0; i < count; i++) {
            cg_sym_add(&cg, api[i].name, api[i].result, false);
            cg_sym_find(&cg, api[i].name)->is_func = true;
        }
    }

    collect_functions(&cg, root);

    for (int i = 0; i < root->children.count; i++) {
        ASTNode *n = root->children.items[i];
        if (n->kind == NODE_INCLUDE && n->sval) {
            const char *v = n->sval;
            if (v[0] == '"' || v[0] == '<')
                emit(&cg, "#include %s\n", v);
        }
    }
    emit(&cg, "\n");

    emit_runtime(&cg);

    emit(&cg,
"#pragma GCC diagnostic push\n"
"#pragma GCC diagnostic ignored \"-Wunused-variable\"\n"
"#pragma GCC diagnostic ignored \"-Wunused-parameter\"\n"
"#pragma GCC diagnostic ignored \"-Wunused-but-set-variable\"\n\n"
    );

    if (cg.opt_level >= 0)
        emit(&cg, "/* Lu opt level: O%d */\n\n", cg.opt_level);

    gen_top_level(&cg, root);

    emit(&cg, "\nint main(void) {\n");

    bool forward_rc = cg.has_user_main && strcmp(cg.user_main_ret, "void") != 0;
    if (forward_rc)
        emit(&cg, "    int _lu_rc = (int)lu_user_main();\n");
    else if (cg.has_user_main)
        emit(&cg, "    lu_user_main();\n");

    emit(&cg, forward_rc ? "    return _lu_rc;\n}\n" : "    return 0;\n}\n");
    emit(&cg, "#pragma GCC diagnostic pop\n");
}
