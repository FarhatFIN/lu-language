#ifndef LU_H
#define LU_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>

typedef enum {
     
    TOK_INCLUDE,          

    TOK_IF,               
    TOK_ELSE,             
    TOK_LOOP,             
    TOK_SET,              

    TOK_DEL,              

    TOK_PTR,              
    TOK_ALLOC,            
    TOK_MEMSET,           
    TOK_MEMCPY,           

    TOK_CASE,             

    TOK_STRUCT,

    TOK_TYPE_INT,
    TOK_TYPE_INT64,
    TOK_TYPE_FLOAT,
    TOK_TYPE_STR,
    TOK_TYPE_BOOL,
    TOK_TYPE_BYTE,
    TOK_TYPE_VOID,

    TOK_INT_LIT,
    TOK_STR_LIT,
    TOK_BOOL_LIT,
    TOK_IDENT,

    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_PERCENT,
    TOK_AMP,         
    TOK_PIPE,        
    TOK_CARET,       
    TOK_TILDE,       
    TOK_LSHIFT,      
    TOK_RSHIFT,      
    TOK_AND,         
    TOK_OR,          
    TOK_BANG,        
    TOK_EQ,          
    TOK_NEQ,         
    TOK_LT,          
    TOK_GT,          
    TOK_LE,          
    TOK_GE,          
    TOK_COLON,       
    TOK_ARROW,       
    TOK_ASSIGN,      
    TOK_DOT,         
    TOK_PTR_ACCESS,  
    TOK_COMMA,
    TOK_SEMICOLON,
    TOK_LPAREN, TOK_RPAREN,
    TOK_LBRACE, TOK_RBRACE,
    TOK_LBRACKET, TOK_RBRACKET,

    TOK_NEWLINE,
    TOK_EOF,
    TOK_UNKNOWN,

    /* Source-only tokens. The parser consumes the lowered dialect. */
    TOK_ERROR,
    TOK_INCL,
    TOK_VID,
    TOK_VAR,
    TOK_PUB,
    TOK_FN,
    TOK_WHILE,
    TOK_FOR,
    TOK_MATCH,
    TOK_PACK,
    TOK_RET,
    TOK_BREAK,
    TOK_CONTINUE,
    TOK_IN,
    TOK_PTR_SLASH,
    TOK_DOTDOT,
} TokenType;

typedef struct {
    TokenType type;
    char     *value;    
    int       line;
    int       col;
} Token;

typedef enum {
    NODE_PROGRAM,
    NODE_INCLUDE,
    NODE_IF,
    NODE_LOOP,
    NODE_LOOP_WHILE,
    NODE_LOOP_EACH,
    NODE_SET,
    NODE_VAR_DECL,
    NODE_FUNC_DECL,
    NODE_FUNC_CALL,
    NODE_RETURN,
    NODE_PTR_DECL,
    NODE_ALLOC,
    NODE_FREE,
    NODE_MEMSET,
    NODE_MEMCPY,
    NODE_STRUCT_DECL,
    NODE_EXPR_BINOP,
    NODE_EXPR_UNOP,
    NODE_EXPR_INDEX,
    NODE_EXPR_FIELD,
    NODE_EXPR_DEREF,
    NODE_EXPR_REF,
    NODE_LITERAL_INT,
    NODE_LITERAL_STR,
    NODE_LITERAL_BOOL,
    NODE_IDENT
} NodeKind;

struct ASTNode;
typedef struct ASTNode ASTNode;

typedef struct {
    ASTNode **items;
    int       count;
    int       cap;
} NodeList;

struct ASTNode {
    NodeKind  kind;
    int       line;

    NodeList  children;

    char     *sval;     
    int64_t   ival;     
    bool      bval;     
    char     *type_name;   
    char     *op;          
    struct ASTNode *lhs;   
};

typedef struct {
    const char *src;
    int         pos;
    int         line;
    int         col;
    int         len;
} Lexer;

typedef struct {
    Token  *tokens;
    int     count;
    int     pos;
} Parser;

#define SYM_MAX 4096

typedef struct {
    char  name[128];
    char  type[32];
    int   block_scope;  
    bool  is_ptr;
    bool  is_func;
    bool  is_const;
    int   decl_line;    
} Symbol;

typedef struct {
    Symbol entries[SYM_MAX];
    int    count;
} SymTable;

#define STRUCT_REG_MAX 256
typedef struct {
    char     name[128];
    ASTNode *node;    
} StructEntry;

typedef struct {
    FILE    *out;
    int      indent;
    int      opt_level;         
    SymTable syms;
    int      label_counter;     

    StructEntry structs[STRUCT_REG_MAX];
    int       struct_count;

    bool has_user_main;
     
    char user_main_ret[32];

    ASTNode *fn_nodes[512];
    char     fn_names[512][128];
    int      fn_node_count;
} Codegen;

Lexer  *lexer_new(const char *src);
void    lexer_free(Lexer *l);
/* Source tokens end with EOF, preceded by TOK_ERROR on lexical failure. */
Token  *lexer_tokenize(Lexer *l, int *out_count);
/* Only for generated code passed directly to parse(). */
Token  *lexer_tokenize_lowered(Lexer *l, int *out_count);
void    tokens_free(Token *toks, int count);
const char *token_type_name(TokenType t);

ASTNode *parse(Token *tokens, int count);
void     ast_free(ASTNode *node);
void     ast_print(ASTNode *node, int depth);

bool  semantic_check(ASTNode *root, SymTable *syms);

typedef struct {
    const char *name;
    const char *result;
    int arity;
    const char *params[4];
} LibraryFunction;
const LibraryFunction *tensor_api(size_t *count);
const LibraryFunction *tensor_function(const char *name);
bool is_tensor_import(const ASTNode *node);
bool has_tensor_import(const ASTNode *root);
void check_library_usage(ASTNode *root);

void  codegen_run(ASTNode *root, FILE *out, int opt_level, bool debug);

char  *lu_strdup(const char *s);
void   node_list_add(NodeList *l, ASTNode *n);
ASTNode *node_new(NodeKind kind, int line);
void   lu_error(int line, const char *fmt, ...);
void   lu_warn(int line, const char *fmt, ...);
extern int g_parse_error_count;   

#endif  
