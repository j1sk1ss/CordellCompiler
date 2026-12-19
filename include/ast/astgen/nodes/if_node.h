#ifndef ASTGEN_IF_NODE_H_
#define ASTGEN_IF_NODE_H_

typedef struct ast_node ast_node_t;

typedef struct {
    ast_node_t* cond;
    ast_node_t* then_branch;
    ast_node_t* else_branch;
} ast_if_node_t;

#ifndef AST_NODE_PARS_INCLUDE
#include <ast/astgen/astgen.h>
#endif

#endif
