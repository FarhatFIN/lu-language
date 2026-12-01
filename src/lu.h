#ifndef LU_H
#define LU_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>

 
 
 
typedef enum {
     
    TOK_LANG_DECL,        
    TOK_IMPORT,           
    TOK_MODE,             
    TOK_DEF_CONST,        
    TOK_DEF_CONFIG,       
    TOK_LANG_BIND,        
    TOK_DEFINE,           
    TOK_INCLUDE,          
    TOK_PRAGMA,           
    TOK_IFDEF,            
    TOK_ENDIF,            

     
    TOK_BLOCK_ID,         
    TOK_BLOCK_END,        
    TOK_IF,               
    TOK_ELIF,             
    TOK_ELSE,             
    TOK_PR,               
    TOK_TO,               
    TOK_LINREF,           
    TOK_FUNC,             
    TOK_CALL,             
    TOK_RETURN,           
    TOK_LOOP,             
    TOK_SET,              
    TOK_OPT,              
    TOK_ANNOT,            

     
    TOK_USER,             
    TOK_SND_MES,          
    TOK_REC,              
    TOK_FWD,              
    TOK_DEL,              

     
    TOK_SERVER,           
    TOK_COR,              
    TOK_INQ,              
    TOK_SEND,             
    TOK_ROUTE,            
    TOK_BCAST,            

     
    TOK_PTR,              
    TOK_REF,              
    TOK_DEREF,            
    TOK_ALLOC,            
    TOK_FREE,             
    TOK_MEMSET,           
    TOK_MEMCPY,           

     
    TOK_TRY,              
    TOK_CATCH,            
    TOK_FINALLY,          
    TOK_THROW,            

     
    TOK_AWAIT,            
    TOK_SPAWN,            
    TOK_CHAN,             
    TOK_CHAN_SEND,        
    TOK_CHAN_RECV,        
    TOK_SELECT,           
    TOK_CASE,             
    TOK_DEFAULT,          
    TOK_EVENT,            
    TOK_ON,               
    TOK_EMIT,             
    TOK_OFF,              

     
    TOK_LOG,              
    TOK_ASSERT,           
    TOK_TRACE,            
    TOK_BREAK_BP,         
    TOK_WATCH,            

     
    TOK_ENUM,
    TOK_STRUCT,
    TOK_UNION,
    TOK_TUPLE,
    TOK_MODULE,
    TOK_NS,
    TOK_USE_NS,

     
    TOK_TYPE_INT,
    TOK_TYPE_INT64,
    TOK_TYPE_FLOAT,
    TOK_TYPE_STR,
    TOK_TYPE_BOOL,
    TOK_TYPE_BYTE,
    TOK_TYPE_IP,
    TOK_TYPE_ID,
    TOK_TYPE_COR,
    TOK_TYPE_MSG,
    TOK_TYPE_LIB,
    TOK_TYPE_VOID,

     
    TOK_CR,             
    TOK_DAM,            
    TOK_ONL,            
    TOK_VL,             
    TOK_OBJ,            
    TOK_FUNC_CALL,      
    TOK_EXP,            
    TOK_CL,             
    TOK_DIST,           

     
    TOK_INT_LIT,
    TOK_FLOAT_LIT,
    TOK_STR_LIT,
    TOK_BOOL_LIT,
    TOK_IP_LIT,
    TOK_IDENT,

     
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_PERCENT,
    TOK_DSTAR,       
    TOK_INC,         
    TOK_DEC,         
    TOK_AMP,         
    TOK_PIPE,        
    TOK_CARET,       
    TOK_TILDE,       
    TOK_LSHIFT,      
    TOK_RSHIFT,      
    TOK_URSHIFT,     
    TOK_AND,         
    TOK_OR,          
    TOK_BANG,        
    TOK_EQ,          
    TOK_NEQ,         
    TOK_LT,          
    TOK_GT,          
    TOK_LE,          
    TOK_GE,          
    TOK_QUESTION,    
    TOK_COLON,       
    TOK_ARROW,       
    TOK_LARROW,      
    TOK_ASSIGN,      
    TOK_PLUS_EQ,     
    TOK_MINUS_EQ,    
    TOK_STAR_EQ,     
    TOK_SLASH_EQ,    
    TOK_PERCENT_EQ,  
    TOK_AMP_EQ,      
    TOK_PIPE_EQ,     
    TOK_CARET_EQ,    
    TOK_LSHIFT_EQ,   
    TOK_RSHIFT_EQ,   
    TOK_DOT,         
    TOK_PTR_ACCESS,  
    TOK_COMMA,
    TOK_SEMICOLON,
    TOK_LPAREN, TOK_RPAREN,
    TOK_LBRACE, TOK_RBRACE,
    TOK_LBRACKET, TOK_RBRACKET,

    TOK_NEWLINE,
    TOK_EOF,
    TOK_UNKNOWN
} TokenType;

 
 
 
typedef struct {
    TokenType type;
    char     *value;    
    int       line;
    int       col;
} Token;

 
 
 
typedef enum {
    NODE_PROGRAM,
    NODE_LANG_DECL,
    NODE_IMPORT,
    NODE_MODE,
    NODE_DEF_CONST,
    NODE_DEF_CONFIG,
    NODE_DEFINE,
    NODE_INCLUDE,
    NODE_BLOCK,          
    NODE_IF,
    NODE_LOOP,
    NODE_LOOP_WHILE,
    NODE_LOOP_EACH,
    NODE_PR,
    NODE_TO,
    NODE_SET,
    NODE_VAR_DECL,
    NODE_FUNC_DECL,
    NODE_FUNC_CALL,
    NODE_RETURN,
    NODE_LINREF,
    NODE_USER_DECL,
    NODE_SERVER_DECL,
    NODE_SEND,
    NODE_RECV,
    NODE_BCAST,
    NODE_ROUTE,
    NODE_INQ,
    NODE_PTR_DECL,
    NODE_ALLOC,
    NODE_FREE,
    NODE_MEMSET,
    NODE_MEMCPY,
    NODE_TRY,
    NODE_THROW,
    NODE_STRUCT_DECL,
    NODE_ENUM_DECL,
    NODE_UNION_DECL,
    NODE_TUPLE_DECL,
    NODE_NAMESPACE,
    NODE_MODULE,
    NODE_ASYNC_FUNC,
    NODE_AWAIT,
    NODE_SPAWN,
    NODE_CHAN_DECL,
    NODE_CHAN_SEND,
    NODE_CHAN_RECV,
    NODE_SELECT,
    NODE_EVENT,
    NODE_ON,
    NODE_EMIT,
    NODE_LOG,
    NODE_ASSERT,
    NODE_ANNOT,
    NODE_OPT,
    NODE_EXPR_BINOP,
    NODE_EXPR_UNOP,
    NODE_EXPR_TERNARY,
    NODE_EXPR_INDEX,
    NODE_EXPR_FIELD,
    NODE_EXPR_DEREF,
    NODE_EXPR_REF,
    NODE_LITERAL_INT,
    NODE_LITERAL_FLOAT,
    NODE_LITERAL_STR,
    NODE_LITERAL_BOOL,
    NODE_LITERAL_IP,
    NODE_LITERAL_COR,
    NODE_IDENT,
     
    NODE_CR,
    NODE_DAM,
    NODE_ONL,
    NODE_FUNC_CALL_GAME,
    NODE_EXP,
    NODE_CL,

     
    NODE_CLASS_DECL = 250,
    NODE_CLASS_BODY,
    NODE_METHOD_DECL,
    NODE_INHERIT,
    NODE_NEW_EXPR,
    NODE_DELETE_EXPR,
    NODE_TEMPLATE_DECL,
    NODE_TEMPLATE_INST,
    NODE_OVERRIDE_DECL,
    NODE_VIRTUAL_DECL,
    NODE_OP_OVERLOAD,
    NODE_DESTRUCTOR,
    NODE_CONSTRUCTOR,
    NODE_INTERFACE_DECL,
    NODE_IMPL_DECL,
    NODE_THIS_EXPR,
    NODE_SUPER_EXPR,
    NODE_OBJ_DECL,
    NODE_CL_CALL,
    NODE_DAM_CALL,
    NODE_ONL_CALL,
    NODE_SND_GOTO,
     
    NODE_FSTRING,        
    NODE_MATCH,          
    NODE_DEFER,          
    NODE_ASM_STMT        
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
    double    fval;     
    bool      bval;     
    int       block_n;  
    char     *type_name;   
    char     *op;          
    char     *annot;       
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

 
 
 
#define BLOCK_REG_MAX 512

typedef struct {
    int   block_n;
    char  pr_expr[256];    
    char  to_answer[256];  
    bool  has_pr;
    bool  has_to;
} BlockInfo;

typedef struct {
    BlockInfo entries[BLOCK_REG_MAX];
    int       count;
} BlockRegistry;

 
 
 

 
 
#define CLASS_REG_MAX 256
typedef struct {
    char     name[128];
    ASTNode *node;    
} ClassEntry;

typedef struct {
    FILE    *out;
    int      indent;
    int      opt_level;         
    bool     debug_mode;
    SymTable syms;
    BlockRegistry breg;
    int      tmp_counter;       
    int      label_counter;     
     
    int      blocks[4096];
    int      block_count;
     
    int      cur_block;
     
    ClassEntry classes[CLASS_REG_MAX];
    int       class_count;
     
    ASTNode *current_class;
     
    bool has_user_main;
     
    char user_main_ret[32];
     
    bool has_asm;
     
 
    char vector_elems[16][32];
    int  vector_elem_count;
     
 
    ASTNode *fn_nodes[512];
    char     fn_names[512][128];
    int      fn_node_count;
} Codegen;

 
 
 

 
Lexer  *lexer_new(const char *src);
void    lexer_free(Lexer *l);
Token  *lexer_tokenize(Lexer *l, int *out_count);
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

 
BlockInfo *breg_find(BlockRegistry *br, int block_n);
BlockInfo *breg_get_or_create(BlockRegistry *br, int block_n);

#endif  
