#include "lu.h"

static void sym_add(SymTable *st, const char *name, const char *type,
                    int scope, bool is_ptr, bool is_func,
                    bool is_const, int decl_line) {
    if (st->count >= SYM_MAX) {
        lu_warn(decl_line, "symbol table full, skipping '%s'", name ? name : "?");
        return;
    }
    Symbol *s = &st->entries[st->count++];
    strncpy(s->name, name ? name : "?", sizeof(s->name) - 1);
    s->name[sizeof(s->name) - 1] = '\0';
    strncpy(s->type, type ? type : "auto", sizeof(s->type) - 1);
    s->type[sizeof(s->type) - 1] = '\0';
    s->block_scope = scope;
    s->is_ptr      = is_ptr;
    s->is_func     = is_func;
    s->is_const    = is_const;
    s->decl_line   = decl_line;
}

static Symbol *sym_find(SymTable *st, const char *name) {
    for (int i = st->count - 1; i >= 0; i--)
        if (!strcmp(st->entries[i].name, name)) return &st->entries[i];
    return NULL;
}

static bool is_backend_builtin(const char *name) {
    return !strcmp(name, "syscall");
}

static Symbol *sym_find_in_scope(SymTable *st, const char *name, int scope) {
    for (int i = 0; i < st->count; i++)
        if (st->entries[i].block_scope == scope &&
            !strcmp(st->entries[i].name, name))
            return &st->entries[i];
    return NULL;
}

static const char *canonical_type(const char *t) {
    if (!t) return NULL;
    if (!strcmp(t, "char")) return "byte";
    if (!strcmp(t, "string")) return "str";
    return t;
}
static bool types_compatible(const char *a, const char *b) {
    if (!a || !b) return true;
    a = canonical_type(a);
    b = canonical_type(b);
    if (!strcmp(a, b)) return true;

    if ((!strcmp(a,"int")   && !strcmp(b,"int64")) ||
        (!strcmp(a,"int64") && !strcmp(b,"int"))   ||
        (!strcmp(a,"int")   && !strcmp(b,"float")) ||
        (!strcmp(a,"float") && !strcmp(b,"int"))   ||
        (!strcmp(a,"byte")  && !strcmp(b,"int"))   ||
        (!strcmp(a,"int")   && !strcmp(b,"byte")))
        return true;

    if ((!strcmp(a,"str") && !strcmp(b,"ptr")) ||
        (!strcmp(a,"ptr") && !strcmp(b,"str")))
        return true;

    return false;
}
static bool is_numeric_type(const char *actual) {
    if (!actual) return false;

    actual = canonical_type(actual);

    return !strcmp(actual, "byte") ||
           !strcmp(actual, "int") ||
           !strcmp(actual, "int64");
}

static const char *infer_type(SymTable *st, ASTNode *n) {
    if (!n) return "void";
    switch (n->kind) {
    case NODE_LITERAL_INT:   return "int";
    case NODE_LITERAL_STR:   return "str";
    case NODE_LITERAL_BOOL:  return "bool";
    case NODE_IDENT: {
        Symbol *s = sym_find(st, n->sval ? n->sval : "");
        if (s) return s->type;
        return "auto";
    }
    case NODE_EXPR_BINOP: {
        const char *lt = infer_type(st, n->children.count > 0 ? n->children.items[0] : NULL);
        const char *rt = infer_type(st, n->children.count > 1 ? n->children.items[1] : NULL);

        const char *op = n->op ? n->op : "";
        if (!strcmp(op,"==") || !strcmp(op,"!=") || !strcmp(op,"<") ||
            !strcmp(op,">")  || !strcmp(op,"<=") || !strcmp(op,">=") ||
            !strcmp(op,"&&") || !strcmp(op,"||") || !strcmp(op,"in"))
            return "bool";

        if (!strcmp(lt,"float") || !strcmp(rt,"float")) return "float";
        if (!strcmp(lt,"int64") || !strcmp(rt,"int64")) return "int64";
        return lt;
    }
    case NODE_EXPR_UNOP:
        return infer_type(st, n->children.count > 0 ? n->children.items[0] : NULL);
    case NODE_FUNC_CALL: {
        Symbol *s = sym_find(st, n->sval ? n->sval : "");
        return s ? s->type : "auto";
    }
    default: return "auto";
    }
}

static void first_pass(ASTNode *node, SymTable *st) {
    if (!node) return;
    if (node->kind == NODE_STRUCT_DECL && node->sval && !sym_find(st, node->sval)) {
        sym_add(st, node->sval, "type", -1, false, false, true, node->line);
    }
    if (node->kind == NODE_FUNC_DECL) {
        if (node->sval && !sym_find(st, node->sval))
            sym_add(st, node->sval, node->type_name ? node->type_name : "void",
                    -1, false, true, false, node->line);
    }
    for (int i = 0; i < node->children.count; i++)
        first_pass(node->children.items[i], st);
}

static void check_node(ASTNode *node, SymTable *st, int scope) {
    if (!node) return;

    switch (node->kind) {

    case NODE_VAR_DECL:
        if (node->sval) {

            if (sym_find_in_scope(st, node->sval, scope))
                lu_warn(node->line, "variable '%s' already declared in this scope (line %d)",
                        node->sval,
                        sym_find_in_scope(st, node->sval, scope)->decl_line);

            const char *inferred = NULL;
            if (node->children.count > 0) {
                ASTNode *init = node->children.items[0];
                if (init->kind != NODE_LITERAL_INT) {
                    inferred = infer_type(st, init);
                }
            }
            sym_add(st, node->sval, node->type_name, scope, false, false, false, node->line);

            if (node->children.count > 0 && node->type_name) {
                ASTNode *init = node->children.items[0];
                if (init->kind != NODE_LITERAL_INT) {
                    if (!types_compatible(node->type_name, inferred) &&
                        strcmp(inferred, "auto") != 0)
                        lu_warn(node->line,
                            "type mismatch: '%s' declared as '%s' but assigned '%s'",
                            node->sval, node->type_name, inferred);
                }
            }
        }
        break;

    case NODE_PTR_DECL:
        if (node->sval) {
            if (sym_find_in_scope(st, node->sval, scope))
                lu_warn(node->line, "pointer '%s' already declared in this scope",
                        node->sval);
            sym_add(st, node->sval, node->type_name, scope, true, false, false, node->line);
        }
        break;

    case NODE_STRUCT_DECL: {
        int struct_scope = node->line;
        for (int i = 0; i < node->children.count; i++) {
            ASTNode *c = node->children.items[i];
            if (c->kind == NODE_VAR_DECL && c->sval) {
                sym_add(st, c->sval, c->type_name, struct_scope, false, false, false, c->line);
            }
        }
        return;
    }

    case NODE_FUNC_DECL:

        if (node->children.count > 0) {

            for (int i = 0; i < node->children.count; i++) {
                ASTNode *c = node->children.items[i];
                if (c->kind == NODE_VAR_DECL && c->sval)
                    sym_add(st, c->sval, c->type_name, node->line, false, false, false, c->line);
            }

            ASTNode *body = node->children.items[node->children.count - 1];
            if (body->kind == NODE_PROGRAM)
                check_node(body, st, node->line);
        }
        return;

    case NODE_FUNC_CALL:
        if (node->sval) {
            const LibraryFunction *fn = tensor_function(node->sval);
            if (fn && sym_find(st, "Tensor") && node->children.count == fn->arity) {
                for (int i = 0; i < fn->arity; i++) {
                    ASTNode *arg = node->children.items[i];
                    const char *actual = infer_type(st, arg);
                    const char *expected = fn->params[i];
                    bool numeric = is_numeric_type(actual);
                    bool valid = !strcmp(actual, expected) ||
                        (!strcmp(expected, "float") && numeric) ||
                        (!strcmp(expected, "int") && numeric);
                    if (!valid && strcmp(actual, "auto"))
                        lu_error(node->line, "'%s' argument %d expects %s, got %s",
                                 fn->name, i + 1, expected, actual);
                }
            }
            if (!is_backend_builtin(node->sval) && !sym_find(st, node->sval)) {
                lu_warn(node->line, "call to undeclared function '%s'", node->sval);
                g_parse_error_count++;
            }
        }
        break;

    case NODE_IDENT:
        if (node->sval &&
            node->sval[0] != '_' &&
            strncmp(node->sval, "__lu_", 5) != 0) {
            char base[128];
            const char *cut = strpbrk(node->sval, ".[");
            if (cut) {
                size_t n = (size_t)(cut - node->sval);
                if (n >= sizeof(base)) n = sizeof(base) - 1;
                memcpy(base, node->sval, n);
                base[n] = '\0';
            } else {
                snprintf(base, sizeof(base), "%s", node->sval);
            }
            if (!sym_find(st, base)) {
                lu_warn(node->line, "use of undeclared identifier '%s'", node->sval);

                g_parse_error_count++;
            }
        }
        break;

    case NODE_SET: {
        if (node->sval) {
            if (strchr(node->sval, '[') || strchr(node->sval, '.') || strstr(node->sval, "->"))
                break;
            Symbol *s = sym_find(st, node->sval);
            if (!s) {
                lu_warn(node->line, "assignment to undeclared variable '%s'", node->sval);
                g_parse_error_count++;
            } else if (s->is_const) {
                lu_warn(node->line, "assignment to constant '%s'", node->sval);
            } else if (node->children.count > 0) {
                const char *inferred = infer_type(st, node->children.items[0]);
                if (!types_compatible(s->type, inferred) &&
                    strcmp(inferred, "auto") != 0)
                    lu_warn(node->line,
                        "type mismatch in set: '%s' is '%s', assigned '%s'",
                        node->sval, s->type, inferred);
            }
        }
        break;
    }

    case NODE_FREE:
        if (node->children.count > 0) {
            ASTNode *arg = node->children.items[0];
            if (arg->kind == NODE_IDENT && arg->sval) {
                Symbol *s = sym_find(st, arg->sval);
                if (s && !s->is_ptr)
                    lu_warn(node->line, "Del on non-pointer '%s'", arg->sval);
                if (!s)
                    lu_warn(node->line, "Del on undeclared '%s'", arg->sval);
            }
        }
        break;

    case NODE_RETURN:

        break;

    case NODE_LOOP_EACH: {

        if (node->children.count > 0) {
            ASTNode *item = node->children.items[0];
            if (item && item->kind == NODE_IDENT && item->sval) {
                sym_add(st, item->sval, "auto", node->line, false, false, false, node->line);
            }
        }
        break;
    }

    default:
        break;
    }

    for (int i = 0; i < node->children.count; i++)
        check_node(node->children.items[i], st, scope);
}

bool semantic_check(ASTNode *root, SymTable *st) {
    check_library_usage(root);

    if (has_tensor_import(root)) {
        size_t count;
        const LibraryFunction *api = tensor_api(&count);
        sym_add(st, "Tensor", "type", -1, false, false, true, 0);
        for (size_t i = 0; i < count; i++)
            sym_add(st, api[i].name, api[i].result, -1, false, true, false, 0);
    }

    first_pass(root, st);

    check_node(root, st, -1);

    return true;
}
