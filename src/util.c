#include "lu.h"
#include <stdarg.h>

int g_parse_error_count = 0;

char *lu_strdup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *d = malloc(len);
    if (!d) { fprintf(stderr, "out of memory\n"); exit(1); }
    memcpy(d, s, len);
    return d;
}

void node_list_add(NodeList *l, ASTNode *n) {
    if (l->count == l->cap) {
        l->cap = l->cap ? l->cap * 2 : 8;
        l->items = realloc(l->items, sizeof(ASTNode*) * l->cap);
        if (!l->items) { fprintf(stderr, "out of memory\n"); exit(1); }
    }
    l->items[l->count++] = n;
}

ASTNode *node_new(NodeKind kind, int line) {
    ASTNode *n = calloc(1, sizeof(ASTNode));
    if (!n) { fprintf(stderr, "out of memory\n"); exit(1); }
    n->kind = kind;
    n->line = line;
    return n;
}

void lu_error(int line, const char *fmt, ...) {
    va_list ap;
    fprintf(stderr, "\033[31m[LU ERROR]\033[0m line %d: ", line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    g_parse_error_count++;
    exit(1);
}

void lu_warn(int line, const char *fmt, ...) {
    va_list ap;
    fprintf(stderr, "\033[33m[LU WARN]\033[0m line %d: ", line);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
}

void ast_free(ASTNode *node) {
    if (!node) return;
    for (int i = 0; i < node->children.count; i++)
        ast_free(node->children.items[i]);
    free(node->children.items);
    free(node->sval);
    free(node->type_name);
    free(node->op);
    ast_free(node->lhs);
    free(node);
}

static const char *node_kind_name(NodeKind k) {
    switch (k) {
    case NODE_PROGRAM:      return "PROGRAM";
    case NODE_INCLUDE:      return "INCLUDE";
    case NODE_IF:           return "IF";
    case NODE_LOOP:         return "LOOP";
    case NODE_LOOP_WHILE:   return "LOOP_WHILE";
    case NODE_LOOP_EACH:    return "LOOP_EACH";
    case NODE_SET:          return "SET";
    case NODE_VAR_DECL:     return "VAR_DECL";
    case NODE_FUNC_DECL:    return "FUNC_DECL";
    case NODE_FUNC_CALL:    return "FUNC_CALL";
    case NODE_RETURN:       return "RETURN";
    case NODE_PTR_DECL:     return "PTR_DECL";
    case NODE_ALLOC:        return "ALLOC";
    case NODE_FREE:         return "FREE";
    case NODE_MEMSET:       return "MEMSET";
    case NODE_MEMCPY:       return "MEMCPY";
    case NODE_STRUCT_DECL:  return "STRUCT";
    case NODE_EXPR_BINOP:    return "BINOP";
    case NODE_EXPR_UNOP:     return "UNOP";
    case NODE_EXPR_INDEX:    return "INDEX";
    case NODE_EXPR_FIELD:    return "FIELD";
    case NODE_EXPR_DEREF:    return "DEREF";
    case NODE_EXPR_REF:      return "REF";
    case NODE_LITERAL_INT:   return "LIT_INT";
    case NODE_LITERAL_STR:   return "LIT_STR";
    case NODE_LITERAL_BOOL:  return "LIT_BOOL";
    case NODE_IDENT:         return "IDENT";
    default:                 return "?";
    }
}

void ast_print(ASTNode *node, int depth) {
    if (!node) return;
    for (int i = 0; i < depth * 2; i++) printf(i % 2 == 0 ? "|" : " ");
    printf("%s", node_kind_name(node->kind));
    if (node->sval)      printf("  sval='%s'", node->sval);
    if (node->type_name) printf("  type='%s'", node->type_name);
    if (node->op)        printf("  op='%s'", node->op);
    if (node->kind == NODE_LITERAL_INT)   printf("  val=%lld", (long long)node->ival);
    if (node->kind == NODE_LITERAL_BOOL)  printf("  val=%s", node->bval?"true":"false");
    printf("  (line %d)\n", node->line);
    for (int i = 0; i < node->children.count; i++)
        ast_print(node->children.items[i], depth + 1);
}
