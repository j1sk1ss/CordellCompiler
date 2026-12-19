#ifndef AST_H_
#define AST_H_

#include <utils.h>

#include <std/mm.h>
#include <std/list.h>
#include <std/stack.h>
#include <std/map.h>
#include <std/set.h>
#include <symtab/symtab_id.h>

#include <prep/token.h>
#include <ast/astgen/annot.h>

typedef struct {
    symbol_id_t                  s_id; /* Scope ID  */
    symbol_id_t                  v_id; /* Object ID */
    symbol_id_t                  t_id; /* Type ID   */
} syntax_info_t;

/* arrdecl_pars.c */
typedef struct {
    struct ast_node*             length;
    struct ast_node*             type;
} ast_array_type_node_t;

/* arrdecl_pars.c */
typedef struct {
    struct ast_node*             name;
    struct ast_node*             length;
    struct ast_node*             type;
    struct ast_node*             init;
} ast_array_decl_node_t;

/* asm_pars.c */
typedef struct {
    struct ast_node*             args;
    struct ast_node*             body;
} ast_asm_node_t;

/* block_pars.c */
typedef struct {
    struct ast_node*             body;
} ast_block_node_t;

/* breakpoint_pars.c */
typedef struct {
    struct ast_node*             message;
} ast_breakpoint_node_t;

/* contdef_pars.c */
typedef struct {
    struct ast_node*             name;
    struct ast_node*             body;
} ast_container_node_t;

/* conv_pars.c */
typedef struct {
    struct ast_node*             type;
    struct ast_node*             value;
} ast_conv_node_t;

/* defer_pars.c */
typedef struct {
    struct ast_node*             call;
} ast_defer_node_t;

/* expr_pars.c */
typedef struct {
    struct ast_node*             left;
    struct ast_node*             right;
} ast_binary_node_t;

/* expr_pars.c */
typedef struct {
    struct ast_node*             target;
    struct ast_node*             index;
} ast_indexation_node_t;

/* expr_pars.c */
typedef struct {
    struct ast_node*             owner;
    struct ast_node*             member;
} ast_member_access_node_t;

/* extern_pars.c */
typedef struct {
    struct ast_node*             decl;
} ast_extern_node_t;

/* funccall_pars.c */
typedef struct {
    struct ast_node*             args;
} ast_call_args_node_t;

/* funccall_pars.c */
typedef struct {
    struct ast_node*             callee;
    struct ast_node*             args;
} ast_call_node_t;

/* funcdef_pars.c */
typedef struct {
    struct ast_node*             ret_type;
} ast_func_name_node_t;

/* funcdef_pars.c */
typedef struct {
    struct ast_node*             name;
    struct ast_node*             args;
    struct ast_node*             ret_type;
    struct ast_node*             body;
} ast_function_node_t;

/* if_pars.c */
typedef struct {
    struct ast_node*             cond;
    struct ast_node*             then_branch;
    struct ast_node*             else_branch;
} ast_if_node_t;

/* init_pars.c */
typedef struct {
    struct ast_node*             values;
} ast_decl_value_node_t;

/* lambda_pars.c */
typedef struct {
    struct ast_node*             args;
    struct ast_node*             body;
} ast_lambda_node_t;

/* loop_pars.c */
typedef struct {
    struct ast_node*             body;
} ast_loop_node_t;

/* place_pars.c */
typedef struct {
    struct ast_node*             buffer;
    struct ast_node*             type;
} ast_place_node_t;

/* return_pars.c */
typedef struct {
    struct ast_node*             value;
} ast_return_node_t;

/* scope_pars.c */
typedef struct {
    struct ast_node*             body;
} ast_scope_node_t;

/* sizeof_pars.c */
typedef struct {
    struct ast_node*             operand;
} ast_sizeof_node_t;

/* start_pars.c */
typedef struct {
    struct ast_node*             args;
    struct ast_node*             body;
} ast_start_node_t;

/* switch_parse.c */
typedef struct {
    struct ast_node*             value;
    struct ast_node*             body;
} ast_case_node_t;

/* switch_parse.c */
typedef struct {
    struct ast_node*             cond;
    struct ast_node*             cases;
} ast_switch_node_t;

/* syscl_pars.c */
typedef struct {
    struct ast_node*             args;
} ast_syscall_node_t;

/* unary_pars.c */
typedef struct {
    struct ast_node*             operand;
} ast_unary_node_t;

/* vardecl_pars.c */
typedef struct {
    struct ast_node*             name;
    struct ast_node*             init;
} ast_var_decl_node_t;

/* while_parse.c */
typedef struct {
    struct ast_node*             cond;
    struct ast_node*             body;
} ast_while_node_t;

typedef struct ast_node {
    token_t*                     t;      /* Linked AST token                           */
                                         /* Note: This token mustn't be freed manualy! */
    token_t*                     bt;     /* Backup AST token                           */
                                         /* Note: If it isn't the 'NULL' value,        */
                                         /* must be freed manualy!                     */
    struct ast_node*             p;      /* Parent pointer                             */
    struct ast_node*             c;      /* Child pointer                              */
    struct ast_node*             self;   /* Hidden linked node for Call nodes only!    */
    struct {
        struct ast_node*         n;      /* Siblings next pointer                      */
        struct ast_node*         t;      /* Siblings list tail                         */
    } siblings;
    list_t                       annots; /* Attached annotations to this node          */
    syntax_info_t                sinfo;  /* Scope information for the current node     */
    union {
        ast_array_decl_node_t    array_decl_node;
        ast_array_type_node_t    array_type_node;
        ast_asm_node_t           asm_node;
        ast_binary_node_t        binary_node;
        ast_block_node_t         block_node;
        ast_breakpoint_node_t    breakpoint_node;
        ast_call_args_node_t     call_args_node;
        ast_call_node_t          call_node;
        ast_case_node_t          case_node;
        ast_container_node_t     container_node;
        ast_conv_node_t          conv_node;
        ast_decl_value_node_t    decl_value_node;
        ast_defer_node_t         defer_node;
        ast_extern_node_t        extern_node;
        ast_func_name_node_t     func_name_node;
        ast_function_node_t      function_node;
        ast_if_node_t            if_node;
        ast_indexation_node_t    indexation_node;
        ast_lambda_node_t        lambda_node;
        ast_loop_node_t          loop_node;
        ast_member_access_node_t member_access_node;
        ast_place_node_t         place_node;
        ast_return_node_t        return_node;
        ast_scope_node_t         scope_node;
        ast_sizeof_node_t        sizeof_node;
        ast_start_node_t         start_node;
        ast_switch_node_t        switch_node;
        ast_syscall_node_t       syscall_node;
        ast_unary_node_t         unary_node;
        ast_var_decl_node_t      var_decl_node;
        ast_while_node_t         while_node;
    };
} ast_node_t;

typedef struct {
    ast_node_t*                  r;      /* AST root.                                  */
    struct {
        sstack_t                 stack;  /* Scope id stack.                            */
    } scopes;
    sstack_t                     types;  /* Types id stack.                            */
    sstack_t                     annots; /* Annotations                                */
    int                          an_off; /* Annotations reserved offset                */
    struct {
        symbol_id_t              pfunc;  /* Parent function pointer                    */
    } carry;
} ast_ctx_t;

/* Create new tree node with a token.
   Note: Avoid token free before tree free.
   Params:
       - `token` - Pointer to token.
                   Note: Can be NULL.
   
   Return a pointer to the node. */
ast_node_t* AST_create_node(token_t* token);

/* Create new tree node with a token.
   Note: Avoid token free before tree free.
   Note 2: In comparison with the 'AST_create_node' function,
           this function preserves the 'tkn' in the 'bt' field.
   Params:
       - `token` - Pointer to token.
                   Note: Can be NULL.
   
   Returns a pointer to the node. */
ast_node_t* AST_create_node_bt(token_t* tkn);

/* Copy a node.
   Params:
       - `n` - Source target node
       - `sp` - Save parent link
       - `sib` - Copy siblings
       - `chld` - Copied children.
       - `stp` - -1 or a type where we should stop.
   
   Return pointer to new deep copied node. */
ast_node_t* AST_copy_node(ast_node_t* n, int sp, int sib, int chld, ast_node_t* stp);

/* Add clild tree node to parent.
   Params:
       - `parent` - Parent tree node.
       - `child` - Tree node that will be added as child to parent node.
   
   Returns 1 if the child was added.
   Return -1 if something goes wrong. */
int AST_add_node(ast_node_t* parent, ast_node_t* child);

/* Insert child tree node at the beginning of the parent's child list.
   Params:
       - `parent` - Parent tree node.
       - `child` - Tree node that will become the first child.
   
   Returns 1 if the child was inserted.
   Returns 0 if something goes wrong. */
int AST_insert_node(ast_node_t* parent, ast_node_t* child);

/* Remove clild tree node to parent.
   Params:
       - `parent` - Parent tree node.
       - `child` - Tree node that will be removed from children in parent node.
   
   Returns 1 if the child was removed.
   Return -1 if something goes wrong. */
int AST_remove_node(ast_node_t* parent, ast_node_t* child);

/* Unload syntax tree with all children and siblings.
   Params:
       - `node` - Tree head.
   
   Returns 1 if freeing succeeds.
   Return -1 if something goes wrong. */
int AST_unload(ast_node_t* node);

/* Hash an ast-node with the crc64 hash function.
   Params:
       - `node` - AST-node.
   
   Return hash sum of the AST-node. */
hash_t AST_hash_node(ast_node_t* node);

/* Hash an ast-node with the crc64 hash function.
   Params:
       - `node` - AST-node.
       - `no_name` - Ignore token's name. 
       - `stp` - Stop token type.
   
   Return hash sum of the AST-node. */
hash_t AST_hash_node_stop(ast_node_t* node, int no_name, token_type_t stp);

#endif