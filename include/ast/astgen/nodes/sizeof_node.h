#ifndef ASTGEN_SIZEOF_NODE_H_
#define ASTGEN_SIZEOF_NODE_H_

typedef struct ast_node ast_node_t;

typedef struct {
    ast_node_t* operand;
} ast_sizeof_node_t;

#ifndef AST_NODE_PARS_INCLUDE
#include <ast/astgen/astgen.h>
#endif

#endif
