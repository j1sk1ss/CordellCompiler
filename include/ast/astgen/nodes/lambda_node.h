#ifndef ASTGEN_LAMBDA_NODE_H_
#define ASTGEN_LAMBDA_NODE_H_

typedef struct ast_node ast_node_t;

typedef struct {
    ast_node_t* args;
    ast_node_t* body;
} ast_lambda_node_t;

#ifndef AST_NODE_PARS_INCLUDE
#include <ast/astgen/astgen.h>
#endif

#endif
