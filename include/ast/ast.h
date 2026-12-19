#ifndef AST_H_
#define AST_H_

#include <utils.h>

#include <std/mm.h>
#include <std/list.h>
#include <std/stack.h>
#include <symtab/symtab_id.h>

#include <prep/token.h>
#include <ast/astgen/annot.h>

typedef struct {
    symbol_id_t          s_id; /* Scope ID  */
    symbol_id_t          v_id; /* Object ID */
    symbol_id_t          t_id; /* Type ID   */
} syntax_info_t;

typedef struct ast_node ast_node_t;
typedef struct ast_ctx ast_ctx_t;

#define AST_NODE_PARS_INCLUDE

#include <ast/astgen/nodes/arrdecl_node.h>
#include <ast/astgen/nodes/asm_node.h>
#include <ast/astgen/nodes/block_node.h>
#include <ast/astgen/nodes/breakpoint_node.h>
#include <ast/astgen/nodes/contdef_node.h>
#include <ast/astgen/nodes/conv_node.h>
#include <ast/astgen/nodes/defer_node.h>
#include <ast/astgen/nodes/expr_node.h>
#include <ast/astgen/nodes/extern_node.h>
#include <ast/astgen/nodes/funccall_node.h>
#include <ast/astgen/nodes/funcdef_node.h>
#include <ast/astgen/nodes/if_node.h>
#include <ast/astgen/nodes/init_node.h>
#include <ast/astgen/nodes/lambda_node.h>
#include <ast/astgen/nodes/loop_node.h>
#include <ast/astgen/nodes/place_node.h>
#include <ast/astgen/nodes/return_node.h>
#include <ast/astgen/nodes/scope_node.h>
#include <ast/astgen/nodes/sizeof_node.h>
#include <ast/astgen/nodes/start_node.h>
#include <ast/astgen/nodes/switch_node.h>
#include <ast/astgen/nodes/syscl_node.h>
#include <ast/astgen/nodes/unary_node.h>
#include <ast/astgen/nodes/vardecl_node.h>
#include <ast/astgen/nodes/while_node.h>
#undef AST_NODE_PARS_INCLUDE

struct ast_node {
    token_t*             t;      /* Linked AST token                           */
                                 /* Note: This token mustn't be freed manualy! */
    token_t*             bt;     /* Backup AST token                           */
                                 /* Note: If it isn't the 'NULL' value,        */ 
                                 /* must be freed manualy!                     */
    struct ast_node*     p;      /* Parent pointer                             */
    struct ast_node*     c;      /* Child pointer                              */
    struct ast_node*     self;   /* Hidden linked node for Call nodes only!    */
    struct {
        struct ast_node* n;      /* Siblings next pointer                      */
        struct ast_node* t;      /* Siblings list tail                         */
    } siblings;
    list_t               annots; /* Attached annotations to this node          */
    syntax_info_t        sinfo;  /* Scope information for the current node     */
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
};

struct ast_ctx {
    ast_node_t*          r;      /* AST root.                                  */
    struct {
        sstack_t         stack;  /* Scope id stack.                            */
    } scopes;
    sstack_t             types;  /* Types id stack.                            */
    sstack_t             annots; /* Annotations                                */
    int                  an_off; /* Annotations reserved offset                */
    struct {
        symbol_id_t      pfunc;  /* Parent function pointer                    */
    } carry;
};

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