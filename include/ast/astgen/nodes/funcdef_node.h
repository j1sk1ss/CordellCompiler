#ifndef ASTGEN_FUNCDEF_NODE_H_
#define ASTGEN_FUNCDEF_NODE_H_

typedef struct ast_node ast_node_t;

typedef struct {
    ast_node_t* ret_type;
} ast_func_name_node_t;

typedef struct {
    ast_node_t* name;
    ast_node_t* args;
    ast_node_t* ret_type;
    ast_node_t* body;
} ast_function_node_t;

#ifndef AST_NODE_PARS_INCLUDE
#include <ast/astgen/astgen.h>
#endif

#endif
