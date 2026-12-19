#ifndef ASTGEN_VARDECL_NODE_H_
#define ASTGEN_VARDECL_NODE_H_

typedef struct ast_node ast_node_t;

typedef struct {
    ast_node_t* name;
    ast_node_t* init;
} ast_var_decl_node_t;

#ifndef AST_NODE_PARS_INCLUDE
#include <ast/astgen/astgen.h>
#endif

#endif
